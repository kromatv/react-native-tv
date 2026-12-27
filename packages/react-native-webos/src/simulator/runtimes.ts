import {
  copyFileSync,
  existsSync,
  mkdirSync,
  mkdtempSync,
  readdirSync,
  readFileSync,
  renameSync,
  rmSync,
  statSync,
  writeFileSync,
} from 'node:fs';
import { basename, dirname, join } from 'node:path';
import { NOTICES_FILE } from '../package-paths.ts';
import { isLocked } from './build-lock.ts';
import {
  instanceFiles,
  instancesDir,
  launcherIn,
  runtimeDir,
  runtimesDir,
  type InstanceFiles,
} from './paths.ts';
import { INSTANCE_NAME } from './instance.ts';
import { RUNTIME_KEY } from './runtime-key.ts';
import type { Task } from '../task.ts';
import { FixableError } from '../errors.ts';
import { tarProgram } from '../tar.ts';
import { mingwStrip } from './llvm-mingw.ts';
import type { SimulatorSystem } from './system.ts';

const USED_FILE = '.rn-webos-used';

/** Which runtime builds {@link pruneRuntimes} leaves besides those an instance runs. */
interface Spared {
  /** How many of the last used ones. */
  readonly newest: number;
  /** Those used within this long. */
  readonly usedWithinMs: number;
}

function namesIn(dir: string, pattern: RegExp): string[] {
  if (!existsSync(dir)) return [];
  return readdirSync(dir).filter((name) => pattern.test(name));
}

/** The name of every instance an app was staged in. */
export function instanceNames(): string[] {
  return namesIn(instancesDir(), INSTANCE_NAME);
}

/** The key of every runtime build, finished or not. */
export function runtimeKeys(): string[] {
  return namesIn(runtimesDir(), RUNTIME_KEY);
}

/** Whether the runtime `key` names is here to run. */
export function isRuntimeBuilt(key: string): boolean {
  return existsSync(launcherIn(runtimeDir(key)));
}

/** The key of the runtime an instance runs, or null when none was staged. */
export function stagedRuntime(files: InstanceFiles): string | null {
  if (!existsSync(files.runtime)) return null;
  const key = readFileSync(files.runtime, 'utf8').trim();
  return RUNTIME_KEY.test(key) ? key : null;
}

/** The lock file of the build of the runtime `key` names. */
export function runtimeLock(key: string): string {
  return `${runtimeDir(key)}.lock`;
}

/** Remembers that an instance runs the runtime `key` names, so {@link pruneRuntimes} removes it last. */
export function markRuntimeUsed(key: string): void {
  writeFileSync(join(runtimeDir(key), USED_FILE), '');
}

function lastUse(key: string): number {
  return statSync(join(runtimeDir(key), USED_FILE), { throwIfNoEntry: false })?.mtimeMs ?? 0;
}

/** Removes the runtime builds no instance runs, none is building and `spared` does not keep, and returns their keys. */
export function pruneRuntimes(spared: Spared): string[] {
  const inUse = new Set(instanceNames().map((name) => stagedRuntime(instanceFiles(name))));
  const oldest = Date.now() - spared.usedWithinMs;
  const removed = runtimeKeys()
    .sort((left, right) => lastUse(right) - lastUse(left))
    .slice(spared.newest)
    .filter((key) => !inUse.has(key) && lastUse(key) <= oldest && !isLocked(runtimeLock(key)));
  for (const key of removed) rmSync(runtimeDir(key), { recursive: true, force: true });
  return removed;
}

/** Installs `archive`, which {@link packRuntime} wrote on another computer, as the runtime `key` names. */
export async function installRuntime(task: Task, key: string, archive: string): Promise<void> {
  mkdirSync(runtimesDir(), { recursive: true });
  const staging = mkdtempSync(join(runtimesDir(), '.install-'));
  try {
    await task.run([tarProgram(), '-xzf', archive, '-C', staging]);
    if (!existsSync(launcherIn(staging))) {
      throw new FixableError(
        `The archive ${archive} holds no simulator runtime`,
        'Publish the archive `rn-webos simulator pack` writes, unchanged.',
      );
    }
    rmSync(runtimeDir(key), { recursive: true, force: true });
    renameSync(staging, runtimeDir(key));
    markRuntimeUsed(key);
  } finally {
    rmSync(staging, { recursive: true, force: true });
  }
}

async function stripDebugInformation(
  task: Task,
  built: string,
  packed: string,
  { platform }: SimulatorSystem,
): Promise<void> {
  await task.run([platform === 'win32' ? mingwStrip() : 'strip', '-S', '-o', packed, built]);
  // macOS starts no executable changed since it was signed.
  if (platform === 'darwin') await task.run(['codesign', '-f', '-s', '-', packed]);
}

/**
 * Writes the build of the runtime `key` names, which runs on `system`, to
 * `archive`: the executable and the libraries beside it, with their symbols and
 * no debug information, and the notices of the software in them.
 */
export async function packRuntime(
  task: Task,
  key: string,
  archive: string,
  system: SimulatorSystem,
): Promise<void> {
  mkdirSync(dirname(archive), { recursive: true });
  const staging = mkdtempSync(join(runtimesDir(), '.pack-'));
  try {
    const packed = launcherIn(staging, system);
    const built = launcherIn(runtimeDir(key), system);
    mkdirSync(dirname(packed), { recursive: true });
    for (const library of namesIn(dirname(built), /\.(?:dylib|dll)$/)) {
      copyFileSync(join(dirname(built), library), join(dirname(packed), library));
    }
    await stripDebugInformation(task, built, packed, system);
    copyFileSync(NOTICES_FILE, join(staging, basename(NOTICES_FILE)));
    await task.run(['tar', '-czf', `${archive}.partial`, '-C', staging, '.']);
    renameSync(`${archive}.partial`, archive);
  } finally {
    rmSync(staging, { recursive: true, force: true });
  }
}
