import { realpathSync } from 'node:fs';
import { rm } from 'node:fs/promises';
import { join } from 'node:path';
import type { AppProject } from '../app/app-project.ts';
import { cacheDir } from '../cache-dir.ts';
import { FixableError } from '../errors.ts';
import { findNativeLibraries } from '../libraries/find-native-libraries.ts';
import { RUNTIME_DIR } from '../package-paths.ts';
import { downloadIfPublished, isPublished } from '../runtime/download.ts';
import type { Task } from '../task.ts';
import { guestRun, guestScript, SIMULATOR_DIR } from './guest.ts';
import { requireBuildPackages } from './machine.ts';
import { runtimeFingerprint } from './runtime-fingerprint.ts';
import { appRuntimeKey, buildSimulatorRuntime } from './simulator-runtime.ts';
import { readSimulatorStatus } from './simulator-status.ts';

/** Where a simulator runtime came from. */
export type RuntimeOrigin = 'built' | 'downloaded' | 'installed';

/** A runtime ready to run an app, by its key. */
export interface ReadyRuntime {
  readonly key: string;
  readonly origin: RuntimeOrigin;
}

function appRuntimeFingerprint(app: AppProject): string {
  const { reactNative, expoModulesCore, expoModulesJsi } = app.packages;
  const libraries = findNativeLibraries(app.root, [reactNative.dir]).libraries;
  const runtime = { name: 'runtime', dir: RUNTIME_DIR };
  const simulator = { name: 'simulator', dir: SIMULATOR_DIR };
  const packages = [runtime, simulator, reactNative, expoModulesCore, expoModulesJsi, ...libraries];
  return runtimeFingerprint(packages.map(({ name, dir }) => ({ name, dir: realpathSync(dir) })));
}

function archiveName(fingerprint: string): string {
  return `react-native-tizen-simulator-linux-${process.arch}-${fingerprint}.tar.gz`;
}

function archiveUrl(base: string, fingerprint: string): string {
  return new URL(archiveName(fingerprint), base.endsWith('/') ? base : `${base}/`).href;
}

async function install(task: Task, base: string, fingerprint: string): Promise<boolean> {
  const archive = join(cacheDir(), 'downloads', 'simulator', archiveName(fingerprint));
  task.progress('downloading');
  if (!(await downloadIfPublished(archiveUrl(base, fingerprint), archive))) return false;
  try {
    await guestRun(task, ['bash', guestScript('install-runtime'), fingerprint, archive]);
  } finally {
    await rm(archive, { force: true });
  }
  return true;
}

async function builtRuntimes(task: Task): Promise<ReadonlySet<string>> {
  const { runtimes } = await readSimulatorStatus(task);
  return new Set(runtimes.filter((runtime) => runtime.built).map((runtime) => runtime.key));
}

/** Compiles the runtime `app` runs on here, where the packages that takes are installed. */
export async function compileSimulatorRuntime(
  task: Task,
  app: AppProject,
  onWait: () => void,
): Promise<ReadyRuntime> {
  await requireBuildPackages(task);
  return { key: await buildSimulatorRuntime(task, app, onWait), origin: 'built' };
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
    const fingerprint = appRuntimeFingerprint(app);
    const built = await builtRuntimes(task);
    if (built.has(fingerprint)) return { key: fingerprint, origin: 'installed' };
    const downloaded = !built.has(appRuntimeKey(app)) && (await install(task, base, fingerprint));
    if (downloaded) return { key: fingerprint, origin: 'downloaded' };
  }
  return compileSimulatorRuntime(task, app, onWait);
}

/**
 * Builds the runtime `app` runs on and writes it to `dir` as the archive its
 * `simulatorRuntimes` serves, and returns the archive's path; null when that
 * place serves it already.
 */
export async function packSimulatorRuntime(
  task: Task,
  app: AppProject,
  dir: string,
  onWait: () => void,
): Promise<string | null> {
  const base = app.config.simulatorRuntimes;
  if (base === undefined) {
    throw new FixableError(
      'The app names no place its simulator runtimes are published',
      'Set `simulatorRuntimes` in the config plugin to the URL of the directory the archive goes to.',
    );
  }
  const fingerprint = appRuntimeFingerprint(app);
  if (await isPublished(archiveUrl(base, fingerprint))) return null;
  const { key } = await compileSimulatorRuntime(task, app, onWait);
  const archive = join(dir, archiveName(fingerprint));
  await guestRun(task, ['bash', guestScript('pack-runtime'), key, archive]);
  return archive;
}
