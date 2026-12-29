import { statSync } from 'node:fs';
import { join, relative } from 'node:path';
import type { AppProject } from '../app/app-project.ts';
import { claimWebOSDir } from '../app/webos-dir.ts';
import { bundleApp, type AppBundle } from '../bundle/bundle-app.ts';
import { formatSize } from '../cli/format.ts';
import type { Reporter } from '../cli/reporter.ts';
import { singleReactNativeIssue } from '../dependencies/react-native-copies.ts';
import type { FixableError } from '../errors.ts';
import { webosMetroIssue } from '../metro/metro-platforms.ts';
import { WEBOS_PLATFORM, type RuntimePlatform } from '../metro/runtime-platform.ts';
import { devBuildHost, devServerBundleStep } from '../package/dev-server-bundle.ts';
import { writeIpk } from '../package/ipk.ts';
import type { LogEndpoint } from '../package/runtime-config.ts';
import { stageAppDir } from '../package/stage-app.ts';
import { ensureCaBundle } from '../runtime/ca-bundle.ts';
import { ensureIcuData } from '../runtime/icu-data.ts';
import { runtimeSteps, type RuntimeApp } from './runtime-steps.ts';

interface PackageRequest {
  readonly app: AppProject;
  /** Where a development build streams its logs; null makes a release build. */
  readonly log: LogEndpoint | null;
  /** The `expo start` origin a development build loads its bundle from. */
  readonly devServer?: string;
}

/** Where the bundle of an app is written before it is packaged. */
export function bundleDir(app: AppProject): string {
  return join(app.webosDir, 'build', 'bundle');
}

/** Bundles the app into Hermes bytecode, as one step, into `outDir` or else the app's `webos/`. */
export function bundleStep(
  reporter: Reporter,
  app: AppProject,
  outDir?: string,
): Promise<AppBundle> {
  return reporter.step(
    'JavaScript bundle',
    (task) => {
      if (outDir !== undefined) return bundleApp(task, app, outDir);
      claimWebOSDir(app.webosDir);
      return bundleApp(task, app, bundleDir(app));
    },
    (bundle) => formatSize(statSync(bundle.bytecode).size),
  );
}

/** The data files every app carries. */
interface DataFiles {
  readonly icuData: string;
  readonly caBundle: string;
}

/** The ICU data trimmed to `locales` and the root certificates, a step each. */
export async function dataFileSteps(
  reporter: Reporter,
  locales: readonly string[],
): Promise<DataFiles> {
  const icuData = await reporter.step(
    'ICU data',
    (task) => ensureIcuData(task, locales),
    (file) => `${locales.join(', ')}, ${formatSize(statSync(file).size)}`,
  );
  const caBundle = await reporter.step(
    'CA certificates',
    (task) => ensureCaBundle(task),
    (file) => formatSize(statSync(file).size),
  );
  return { icuData, caBundle };
}

/** A built package and the app it installs. */
export interface BuiltPackage {
  readonly ipk: string;
  readonly appId: string;
}

/**
 * Fails, a step each, unless the app loads one react-native and its Metro
 * config bundles for `platform`; `metroIssue` says why it does not.
 */
export async function appSetupSteps(
  reporter: Reporter,
  app: RuntimeApp,
  platform: RuntimePlatform = WEBOS_PLATFORM,
  metroIssue: (root: string) => FixableError | null = webosMetroIssue,
): Promise<void> {
  await reporter.step(
    'React Native',
    () => {
      const issue = singleReactNativeIssue(app.root);
      return issue === null ? Promise.resolve() : Promise.reject(issue);
    },
    () => `${app.packages.reactNative.name} ${app.packages.reactNative.version}`,
  );
  await reporter.step(
    'Metro config',
    () => {
      const issue = metroIssue(app.root);
      return issue === null ? Promise.resolve() : Promise.reject(issue);
    },
    () => `knows ${platform}`,
  );
}

/**
 * Builds an `.ipk` from scratch or incrementally: the native runtime, the
 * bytecode bundle, the ICU data and the CA bundle, the app directory in the
 * app's `webos/`, then the package beside it. Fails fast, before any
 * compiling, when the app loads more than one react-native or Metro cannot
 * bundle for webOS.
 */
export async function packageSteps(
  reporter: Reporter,
  request: PackageRequest,
): Promise<BuiltPackage> {
  const { app } = request;
  claimWebOSDir(app.webosDir);
  await appSetupSteps(reporter, app);
  const flavour = request.log === null ? 'release' : 'development';
  const runtime = await runtimeSteps(reporter, app, flavour);
  const bundle =
    request.devServer === undefined
      ? await bundleStep(reporter, app)
      : await devServerBundleStep(reporter, app, bundleDir(app), request.devServer, () =>
          devBuildHost(request.log),
        );
  const data = await dataFileSteps(reporter, app.config.locales);
  const appDir = await reporter.step(
    'App directory',
    () => stageAppDir({ app, runtime, bundle, log: request.log, ...data }),
    (dir) => relative(process.cwd(), dir) || '.',
  );
  const written = await reporter.step(
    'Package',
    () => writeIpk({ appDir, outDir: app.webosDir }),
    (ipk) => `${flavour} runtime, installs ${formatSize(ipk.installedSize)}`,
  );
  return { ipk: written.file, appId: written.appId };
}
