import { existsSync, readdirSync } from 'node:fs';
import { mkdir, rm, writeFile } from 'node:fs/promises';
import { createRequire } from 'node:module';
import { join } from 'node:path';
import type { ExpoApp } from '../app/expo-app.ts';
import { FixableError } from '../errors.ts';
import { localesWithoutIntlData } from '../metro/intl-locale-data.ts';
import { INTL_LOCALES_ENV } from '../metro/webos-babel-transformer-env.ts';
import { WEBOS_PLATFORM, type RuntimePlatform } from '../metro/runtime-platform.ts';
import type { Task } from '../task.ts';
import { locateHermesc } from './hermesc.ts';

/** The file the native host loads, inside a package's `res` directory. */
export const BYTECODE_FILE = bytecodeFile(WEBOS_PLATFORM);

const BUNDLE_MARKER = '.rn-webos-bundle';

/** The name of the bytecode bundled for `platform`. */
export function bytecodeFile(platform: RuntimePlatform): string {
  return `index.${platform}.hbc`;
}

function javascriptFile(platform: RuntimePlatform): string {
  return `index.${platform}.js`;
}

/** What of an app {@link bundleApp} reads. */
export interface BundledApp extends Pick<ExpoApp, 'root' | 'entryFile' | 'packages'> {
  readonly config: { readonly locales: readonly string[] };
}

/** What {@link bundleApp} wrote. */
export interface AppBundle {
  readonly javascript: string;
  readonly bytecode: string;
  readonly assetsDir: string;
  /** A dev server the runtime loads the bundle from, instead of `bytecode`. */
  readonly bundleUrl?: string;
}

function requireIntlData(locales: readonly string[]): void {
  const missing = localesWithoutIntlData(locales);
  if (missing.length === 0) return;
  throw new FixableError(
    `locales: no Intl data for ${missing.join(', ')}`,
    'Name locales FormatJS has data for, such as fr or pt-PT.',
  );
}

function bundledBefore(outDir: string, platform: RuntimePlatform): boolean {
  return [BUNDLE_MARKER, javascriptFile(platform)].some((name) => existsSync(join(outDir, name)));
}

async function claimBundleDir(outDir: string, platform: RuntimePlatform): Promise<void> {
  if (existsSync(outDir) && readdirSync(outDir).length > 0 && !bundledBefore(outDir, platform)) {
    throw new FixableError(
      `${outDir} holds files rn-webos did not write`,
      'Bundle into a new or empty directory: every bundle replaces the assets/ folder of the one it writes to.',
    );
  }
  await mkdir(outDir, { recursive: true });
  await writeFile(join(outDir, BUNDLE_MARKER), '');
}

/**
 * Bundles the app for `platform` with Expo's own `export:embed`, through the app's
 * Metro config, with Intl data for the app's locales, then compiles the bundle
 * to Hermes bytecode. Refuses an `outDir` that holds files of another origin.
 */
export async function bundleApp(
  task: Task,
  app: BundledApp,
  outDir: string,
  platform: RuntimePlatform = WEBOS_PLATFORM,
): Promise<AppBundle> {
  requireIntlData(app.config.locales);
  await claimBundleDir(outDir, platform);
  const bundle: AppBundle = {
    javascript: join(outDir, javascriptFile(platform)),
    bytecode: join(outDir, bytecodeFile(platform)),
    assetsDir: join(outDir, 'assets'),
  };
  await rm(bundle.assetsDir, { recursive: true, force: true });
  await mkdir(bundle.assetsDir, { recursive: true });
  const expoCli = createRequire(join(app.packages.expo.dir, 'package.json')).resolve('./bin/cli');
  task.progress('Metro');
  await task.run(
    [
      'node',
      expoCli,
      'export:embed',
      '--platform',
      platform,
      '--dev',
      'false',
      '--entry-file',
      app.entryFile,
      '--bundle-output',
      bundle.javascript,
      // Metro writes each asset at its httpServerLocation, which already starts with `assets/`.
      '--assets-dest',
      outDir,
    ],
    { cwd: app.root, env: { ...process.env, [INTL_LOCALES_ENV]: app.config.locales.join(',') } },
  );
  task.progress('Hermes');
  const hermesc = await locateHermesc(task, app.packages.reactNative);
  await task.run([hermesc, '-emit-binary', '-O', '-w', '-out', bundle.bytecode, bundle.javascript]);
  return bundle;
}
