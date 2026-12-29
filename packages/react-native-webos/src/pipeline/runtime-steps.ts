import { statSync } from 'node:fs';
import type { ExpoApp } from '../app/expo-app.ts';
import { formatSize } from '../cli/format.ts';
import type { Reporter } from '../cli/reporter.ts';
import {
  describeLibraries,
  prepareNativeLibraries,
} from '../libraries/prepare-native-libraries.ts';
import {
  compileRuntime,
  ensureCodegen,
  runtimeBuildDirs,
  type RuntimeBuildDirs,
  type RuntimeFlavour,
} from '../runtime/build-runtime.ts';
import {
  ensureHermesHostCompilers,
  hermesHostCompilers,
  type HermesHostCompilers,
} from '../runtime/hermes-host.ts';
import { ensureWebOSSdk } from '../sysroot/webos-sdk.ts';

/** The app a runtime is compiled for. */
export type RuntimeApp = Pick<ExpoApp, 'root' | 'packages'>;

/** What {@link runtimeInputSteps} prepared. */
interface RuntimeInputs {
  readonly hermes: HermesHostCompilers;
  readonly nativeLibrariesFile: string;
}

/**
 * Prepares the Hermes host compilers, React Native's codegen and the app's
 * native libraries, a step each, for a runtime built in `dirs`.
 */
export async function runtimeInputSteps(
  reporter: Reporter,
  app: RuntimeApp,
  dirs: RuntimeBuildDirs,
): Promise<RuntimeInputs> {
  const cachedHermes = hermesHostCompilers();
  const hermes = await reporter.step(
    'Hermes compilers',
    (task) => ensureHermesHostCompilers(task),
    (built) => (cachedHermes.built ? 'cached' : `hermes ${built.version}`),
  );
  await reporter.step(
    'React Native codegen',
    () => ensureCodegen(app.packages.reactNative, dirs.codegen),
    (ran) =>
      ran ? `${app.packages.reactNative.name} ${app.packages.reactNative.version}` : 'cached',
  );
  const nativeLibraries = await reporter.step(
    'Native libraries',
    () => prepareNativeLibraries(app.root, app.packages.reactNative, dirs.nativeLibraries),
    (prepared) => describeLibraries(prepared.libraries),
  );
  for (const warning of nativeLibraries.warnings) reporter.note(warning);
  return { hermes, nativeLibrariesFile: nativeLibraries.file };
}

/**
 * Prepares the SDK and what {@link runtimeInputSteps} does, then compiles the
 * TV runtime of `flavour`. Every step is skipped or incremental when its
 * inputs did not change. Returns the executable's path.
 */
export async function runtimeSteps(
  reporter: Reporter,
  app: RuntimeApp,
  flavour: RuntimeFlavour,
): Promise<string> {
  const sdk = await reporter.step(
    'Toolchain',
    (task) => ensureWebOSSdk(task),
    (found) => (found.reused ? 'cached' : `SDK ${found.version} extracted`),
  );
  const dirs = runtimeBuildDirs(app.packages.reactNative, flavour);
  const inputs = await runtimeInputSteps(reporter, app, dirs);
  return reporter.step(
    'Native runtime',
    (task) =>
      compileRuntime(task, {
        sdk,
        flavour,
        packages: app.packages,
        dirs,
        ...inputs,
      }),
    (executable) => `${flavour}, ${formatSize(statSync(executable).size)}`,
  );
}
