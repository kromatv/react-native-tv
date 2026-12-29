import { existsSync, statSync } from 'node:fs';
import { formatSize } from '../cli/format.ts';
import type { Reporter } from '../cli/reporter.ts';
import { FixableError } from '../errors.ts';
import { RUNTIME_DIR } from '../package-paths.ts';
import { runtimeInputSteps, type RuntimeApp } from '../pipeline/runtime-steps.ts';
import { RUNTIME_EXECUTABLE, runtimeBuildDirs } from '../runtime/build-runtime.ts';
import { buildCMakeProject } from '../runtime/cmake.ts';
import { ccacheEnvironment, simulatorDefinitions } from '../simulator/simulator-build.ts';

/**
 * Compiles the runtime for a Linux computer against `app`'s react-native, Expo
 * and native libraries, with no dev server tooling, a step for each thing it
 * needs. Returns the executable's path.
 */
export async function linuxRuntimeSteps(reporter: Reporter, app: RuntimeApp): Promise<string> {
  const dirs = runtimeBuildDirs(app.packages.reactNative, 'linux');
  const { hermes, nativeLibrariesFile } = await runtimeInputSteps(reporter, app, dirs);
  return reporter.step(
    'Native runtime',
    async (task) => {
      await buildCMakeProject(task, {
        source: RUNTIME_DIR,
        build: dirs.cmake,
        definitions: {
          ...simulatorDefinitions({
            packages: app.packages,
            codegen: dirs.codegen,
            hermesCompilers: hermes.importFile,
            nativeLibrariesFile,
          }),
          RN_WEBOS_LINUX: 'ON',
          RN_WEBOS_DEVELOPMENT: 'OFF',
          CMAKE_BUILD_TYPE: 'Release',
        },
        targets: [RUNTIME_EXECUTABLE],
        env: ccacheEnvironment(dirs.cmake),
      });
      if (existsSync(dirs.executable)) return dirs.executable;
      throw new FixableError(
        `The runtime build produced no ${dirs.executable}`,
        'Run again with --verbose to see what CMake and Ninja printed.',
      );
    },
    (executable) => formatSize(statSync(executable).size),
  );
}
