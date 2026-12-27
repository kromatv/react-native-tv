import { realpathSync } from 'node:fs';
import { join } from 'node:path';
import type { AppProject } from '../app/app-project.ts';
import { cacheDir } from '../cache-dir.ts';
import { bundledImplementations } from '../libraries/bundled-implementations.ts';
import { findNativeLibraries } from '../libraries/find-native-libraries.ts';
import { prepareNativeLibraries } from '../libraries/prepare-native-libraries.ts';
import { RUNTIME_DIR } from '../package-paths.ts';
import { ensureCodegen, RUNTIME_EXECUTABLE } from '../runtime/build-runtime.ts';
import { buildCMakeProject, sourcesKey } from '../runtime/cmake.ts';
import { ensureHermesHostCompilers } from '../runtime/hermes-host.ts';
import type { Task } from '../task.ts';
import { withLock } from './build-lock.ts';
import { runtimeDir } from './paths.ts';
import { simulatorRuntimeKey } from './runtime-key.ts';
import { markRuntimeUsed, pruneRuntimes, runtimeLock } from './runtimes.ts';
import { ccacheEnvironment, simulatorDefinitions } from './simulator-build.ts';
import { ensureLlvmMingw } from './llvm-mingw.ts';
import { thisSystem, type SimulatorSystem } from './system.ts';

const KEPT_RUNTIMES = 4;
const KEPT_FOR_MS = 30 * 60 * 1000;

/**
 * The key of the build `app` runs on under `system`: this package's runtime/,
 * the app's react-native, Expo core and native libraries.
 */
export function appRuntimeKey(app: AppProject, system: SimulatorSystem = thisSystem()): string {
  const { reactNative, expoModulesCore, expoModulesJsi } = app.packages;
  const bundled = bundledImplementations();
  const libraries = findNativeLibraries(app.root, [reactNative.dir]).libraries.map((library) => ({
    name: library.name,
    version: library.version,
    dir: realpathSync(library.dir),
    implementation: library.declaredWebOSCMake ?? bundled.get(library.name) ?? null,
  }));
  const runtime = { name: 'runtime', version: '', dir: RUNTIME_DIR };
  const packages = [runtime, reactNative, expoModulesCore, expoModulesJsi].map((pkg) => ({
    ...pkg,
    dir: realpathSync(pkg.dir),
  }));
  return simulatorRuntimeKey({ packages, libraries, system });
}

/**
 * Builds the `react-native-webos` executable for the simulator on `system` from
 * this package's runtime/, against the app's react-native and with its native
 * libraries, in the build those libraries key, and returns the key.
 * Incremental. Apps with the same libraries share the build, so this waits
 * for one already running in it, and calls `onWait` when it does.
 */
export async function buildSimulatorRuntime(
  task: Task,
  app: AppProject,
  onWait: () => void,
  system: SimulatorSystem = thisSystem(),
): Promise<string> {
  const { reactNative } = app.packages;
  const key = appRuntimeKey(app, system);
  const sources = sourcesKey(RUNTIME_DIR, reactNative.dir);
  const name = `${reactNative.name}-${reactNative.version}-simulator-${sources}`;
  const root = join(cacheDir(), 'runtime', name);
  const codegen = join(root, 'codegen');
  task.progress('codegen');
  await ensureCodegen(reactNative, codegen);
  const libraries = await prepareNativeLibraries(
    app.root,
    reactNative,
    join(root, 'runtimes', key),
  );
  await withLock(runtimeLock(key), onWait, async () => {
    const hermes = await ensureHermesHostCompilers(task);
    const llvmMingw = system.platform === 'win32' ? await ensureLlvmMingw(task) : null;
    const build = runtimeDir(key);
    task.progress('compiling');
    await buildCMakeProject(task, {
      source: RUNTIME_DIR,
      build,
      definitions: simulatorDefinitions({
        packages: app.packages,
        codegen,
        hermesCompilers: hermes.importFile,
        nativeLibrariesFile: libraries.file,
        ...(llvmMingw === null ? {} : { windows: { llvmMingw, arch: system.arch } }),
      }),
      targets: [RUNTIME_EXECUTABLE],
      env: ccacheEnvironment(build),
    });
    markRuntimeUsed(key);
  });
  pruneRuntimes({ newest: KEPT_RUNTIMES, usedWithinMs: KEPT_FOR_MS });
  return key;
}

/** Removes every runtime build no instance runs, and returns their keys. */
export function cleanSimulatorRuntimes(): string[] {
  return pruneRuntimes({ newest: 0, usedWithinMs: 0 });
}
