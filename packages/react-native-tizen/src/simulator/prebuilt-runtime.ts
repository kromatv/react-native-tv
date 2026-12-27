import { existsSync, realpathSync } from 'node:fs';
import { rm } from 'node:fs/promises';
import { basename, join } from 'node:path';
import type { AppProject } from '../app/app-project.ts';
import { cacheDir } from '../cache-dir.ts';
import { FixableError } from '../errors.ts';
import { findNativeLibraries } from '../libraries/find-native-libraries.ts';
import { RUNTIME_DIR, SIMULATOR_DIR } from '../package-paths.ts';
import { downloadIfPublished, isPublished } from '../runtime/download.ts';
import type { Task } from '../task.ts';
import { requireToBuild } from './requirements.ts';
import { runtimeFingerprint } from './runtime-fingerprint.ts';
import { installRuntime, isRuntimeBuilt, packRuntime } from './runtimes.ts';
import { appRuntimeKey, buildSimulatorRuntime } from './simulator-runtime.ts';
import { systemName, thisSystem, type SimulatorSystem } from './system.ts';

/** Where a simulator runtime came from. */
export type RuntimeOrigin = 'built' | 'downloaded' | 'installed' | 'unpacked';

/** A runtime ready to run an app, by its key. */
export interface ReadyRuntime {
  readonly key: string;
  readonly origin: RuntimeOrigin;
}

function appRuntimeFingerprint(app: AppProject, system: SimulatorSystem): string {
  const { reactNative, expoModulesCore, expoModulesJsi } = app.packages;
  const libraries = findNativeLibraries(app.root, [reactNative.dir]).libraries;
  const runtime = { name: 'runtime', dir: RUNTIME_DIR };
  const simulator = { name: 'simulator', dir: SIMULATOR_DIR };
  const packages = [runtime, simulator, reactNative, expoModulesCore, expoModulesJsi, ...libraries];
  return runtimeFingerprint(
    packages.map(({ name, dir }) => ({ name, dir: realpathSync(dir) })),
    system,
  );
}

function archiveName(fingerprint: string, system: SimulatorSystem): string {
  return `react-native-tizen-simulator-${systemName(system)}-${fingerprint}.tar.gz`;
}

function archiveUrl(base: string, name: string): string {
  return new URL(name, base.endsWith('/') ? base : `${base}/`).href;
}

async function install(task: Task, base: string, fingerprint: string): Promise<boolean> {
  const name = archiveName(fingerprint, thisSystem());
  const archive = join(cacheDir(), 'downloads', 'simulator', name);
  task.progress('downloading');
  if (!(await downloadIfPublished(archiveUrl(base, name), archive))) return false;
  try {
    await installRuntime(task, fingerprint, archive);
  } finally {
    await rm(archive, { force: true });
  }
  return true;
}

/** Compiles the runtime `app` runs on, for `system`, where the packages that takes are installed. */
export async function compileSimulatorRuntime(
  task: Task,
  app: AppProject,
  onWait: () => void,
  system: SimulatorSystem = thisSystem(),
): Promise<ReadyRuntime> {
  await requireToBuild(task, system);
  return { key: await buildSimulatorRuntime(task, app, onWait, system), origin: 'built' };
}

/**
 * Makes the runtime `app` runs on ready. An app whose config names
 * `simulatorRuntimes` takes the one published there for its native code, so a
 * computer that never compiled it starts in seconds; an app built here before,
 * or with nothing published for it, is built here.
 */
export async function readySimulatorRuntime(
  task: Task,
  app: AppProject,
  onWait: () => void,
): Promise<ReadyRuntime> {
  const base = app.config.simulatorRuntimes;
  if (base !== undefined) {
    const fingerprint = appRuntimeFingerprint(app, thisSystem());
    if (isRuntimeBuilt(fingerprint)) return { key: fingerprint, origin: 'installed' };
    const compiledHere = isRuntimeBuilt(appRuntimeKey(app));
    const downloaded = !compiledHere && (await install(task, base, fingerprint));
    if (downloaded) return { key: fingerprint, origin: 'downloaded' };
  }
  return compileSimulatorRuntime(task, app, onWait);
}

/**
 * Installs the runtime {@link packSimulatorRuntime} wrote to `archive`, and
 * refuses one of other native code than `app`'s or of another system.
 */
export async function unpackSimulatorRuntime(
  task: Task,
  app: AppProject,
  archive: string,
): Promise<ReadyRuntime> {
  const system = thisSystem();
  const key = appRuntimeFingerprint(app, system);
  const expected = archiveName(key, system);
  if (!existsSync(archive) || basename(archive) !== expected) {
    throw new FixableError(
      `${archive} is not the runtime archive of this app on this computer, ${expected}`,
      `Write it with \`rn-tizen simulator pack --for ${systemName(system)}\` from the app as it is here.`,
    );
  }
  if (!isRuntimeBuilt(key)) await installRuntime(task, key, archive);
  return { key, origin: 'unpacked' };
}

/**
 * Builds the runtime `app` runs on, for `system`, and writes it to `dir` as an
 * archive, and returns the archive's path; null when the app's
 * `simulatorRuntimes` serves it already.
 */
export async function packSimulatorRuntime(
  task: Task,
  app: AppProject,
  { dir, system }: { readonly dir: string; readonly system: SimulatorSystem },
  onWait: () => void,
): Promise<string | null> {
  const base = app.config.simulatorRuntimes;
  const name = archiveName(appRuntimeFingerprint(app, system), system);
  if (base !== undefined && (await isPublished(archiveUrl(base, name)))) return null;
  const { key } = await compileSimulatorRuntime(task, app, onWait, system);
  const archive = join(dir, name);
  await packRuntime(task, key, archive, system);
  return archive;
}
