import { existsSync, statSync } from 'node:fs';
import { formatSize } from '../cli/format.ts';
import type { Reporter } from '../cli/reporter.ts';
import { FixableError } from '../errors.ts';
import { RUNTIME_DIR } from '../package-paths.ts';
import { runtimeInputSteps, type RuntimeApp } from '../pipeline/runtime-steps.ts';
import {
  RUNTIME_EXECUTABLE,
  runtimeBuildDirs,
  type ComputerTarget,
} from '../runtime/build-runtime.ts';
import { buildCMakeProject } from '../runtime/cmake.ts';
import { ensureLlvmMingw } from '../simulator/llvm-mingw.ts';
import { ccacheEnvironment, simulatorDefinitions } from '../simulator/simulator-build.ts';

/** What a runtime for a computer is compiled for. */
export interface ComputerRuntime {
  readonly target: ComputerTarget;
  /** Added to the CMake definitions. */
  readonly definitions?: Readonly<Record<string, string>>;
}

/**
 * Compiles the runtime for a computer against `app`'s react-native, Expo and
 * native libraries, with no dev server tooling, a step for each thing it
 * needs. Returns the executable's path.
 */
export async function computerRuntimeSteps(
  reporter: Reporter,
  app: RuntimeApp,
  { target, definitions }: ComputerRuntime,
): Promise<string> {
  const dirs = runtimeBuildDirs(app.packages.reactNative, target);
  const { hermes, nativeLibrariesFile } = await runtimeInputSteps(reporter, app, dirs);
  return reporter.step(
    'Native runtime',
    async (task) => {
      const windows =
        target === 'windows' ? { llvmMingw: await ensureLlvmMingw(task), arch: 'x64' } : undefined;
      await buildCMakeProject(task, {
        source: RUNTIME_DIR,
        build: dirs.cmake,
        definitions: {
          ...simulatorDefinitions({
            packages: app.packages,
            codegen: dirs.codegen,
            hermesCompilers: hermes.importFile,
            nativeLibrariesFile,
            windows,
          }),
          RN_WEBOS_COMPUTER: 'ON',
          RN_WEBOS_DEVELOPMENT: 'OFF',
          CMAKE_BUILD_TYPE: 'Release',
          ...definitions,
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
