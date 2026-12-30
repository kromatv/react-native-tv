import { existsSync } from 'node:fs';
import { createRequire } from 'node:module';
import { dirname, extname, join, relative, sep } from 'node:path';
import { fileURLToPath } from 'node:url';
import { appIntlLocales } from './app-locales.ts';
import { INTL_LOCALES_ENV, upstreamTransformerEnv } from './webos-babel-transformer-env.ts';
import { LIST_FOCUS_GUIDE_STYLE_MODULE } from './webos-list-focus-guide.ts';

/** The platform name a webOS bundle is requested with. */
export const WEBOS_PLATFORM = 'webos';

/** The platform name a bundle for a Linux computer, such as a Steam Deck, is requested with. */
export const LINUX_PLATFORM = 'linux';

/** The platform name a bundle for a Windows computer is requested with. */
export const WINDOWS_PLATFORM = 'windows';

/** The platform name a bundle for a Mac is requested with. */
export const MACOS_PLATFORM = 'macos';

/** A platform whose apps this package's runtime draws. */
export type RuntimePlatform =
  | typeof WEBOS_PLATFORM
  | typeof LINUX_PLATFORM
  | typeof WINDOWS_PLATFORM
  | typeof MACOS_PLATFORM;

/** The platform whose sources the bundle of a {@link RuntimePlatform} falls back to. */
export const FALLBACK_PLATFORM = 'android';

const OVERRIDES_DIR = fileURLToPath(new URL('../../react-native-overrides/', import.meta.url));
const OVERRIDE_EXTENSIONS = ['.ts', '.js'] as const;
const LIST_FOCUS_GUIDE_STYLE_FILE = join(
  OVERRIDES_DIR,
  'Libraries',
  'Lists',
  'list-focus-guide-style.ts',
);

type Resolution =
  | { readonly type: 'sourceFile'; readonly filePath: string }
  | { readonly type: 'assetFiles'; readonly filePaths: readonly string[] }
  | { readonly type: 'empty' };

interface ResolutionContext {
  readonly resolveRequest: ResolveRequest;
  readonly originModulePath?: string;
}

type ResolveRequest = (
  context: ResolutionContext,
  moduleName: string,
  platform: string | null,
) => Resolution;

/** The part of a Metro config {@link withWebOS} reads and extends. */
export interface MetroConfigLike {
  readonly projectRoot?: string;
  readonly resolver?: {
    readonly platforms?: readonly string[];
    readonly resolveRequest?: ResolveRequest | null;
    readonly [key: string]: unknown;
  };
  readonly transformer?: {
    readonly babelTransformerPath?: string;
    readonly [key: string]: unknown;
  };
  readonly [key: string]: unknown;
}

const SOURCE_FILE = /^(.*?)(?:\.(?:android|native))?(\.[cm]?[jt]sx?)$/;
const TWIN_EXTENSIONS = ['.ts', '.tsx', '.js', '.jsx', '.mjs', '.cjs'] as const;

// A library's `.windows.*` file is react-native-windows', and its `.macos.*` one
// react-native-macos', for native views this runtime does not have.
const SHARED_NAMES: ReadonlySet<RuntimePlatform> = new Set([WINDOWS_PLATFORM, MACOS_PLATFORM]);
const isOfAnotherRuntime = (filePath: string, platform: RuntimePlatform) =>
  SHARED_NAMES.has(platform) && filePath.includes(`node_modules${sep}`);

function twinOf(filePath: string, platform: RuntimePlatform): string | null {
  if (isOfAnotherRuntime(filePath, platform)) return null;
  const match = SOURCE_FILE.exec(filePath);
  if (match === null) return null;
  const stem = match[1] ?? '';
  if (stem.endsWith(`.${platform}`)) return null;
  for (const extension of TWIN_EXTENSIONS) {
    const candidate = `${stem}.${platform}${extension}`;
    if (existsSync(candidate)) return candidate;
  }
  return null;
}

function overrideFor(
  reactNativeDir: string,
  filePath: string,
  platform: RuntimePlatform,
): string | null {
  const fromReactNative = relative(reactNativeDir, filePath);
  if (fromReactNative.startsWith('..') || fromReactNative.includes(`node_modules${sep}`))
    return null;
  const stem = fromReactNative
    .replace(/\.android\.[cm]?[jt]sx?$/, '')
    .replace(/\.[cm]?[jt]sx?$/, '');
  for (const owner of [platform, WEBOS_PLATFORM]) {
    for (const extension of OVERRIDE_EXTENSIONS) {
      const candidate = join(OVERRIDES_DIR, `${stem}.${owner}${extension}`);
      if (existsSync(candidate)) return candidate;
    }
  }
  return null;
}

function wrapBabelTransformer(
  upstream: string | undefined,
  platform: RuntimePlatform,
): string | undefined {
  const wrapper = fileURLToPath(
    new URL(`./${platform}-babel-transformer${extname(import.meta.url)}`, import.meta.url),
  );
  if (upstream === undefined || upstream === wrapper) return upstream;
  process.env[upstreamTransformerEnv(platform)] = upstream;
  return wrapper;
}

function resolveReactNativeDir(projectRoot: string): string {
  return dirname(
    createRequire(join(projectRoot, 'package.json')).resolve('react-native/package.json'),
  );
}

/**
 * Teaches a Metro config (Expo's `getDefaultConfig`, or React Native's)
 * `platform`. A module resolves as it would for Android, which is what
 * React Native's own sources are closest to on a TV; then a file named after
 * the platform beside the file found wins, such as a `.webos.*` one, and the few
 * React Native files this package's runtime replaces are swapped for this package's versions, except in the twin or replacement
 * itself, which may import the file it wraps. The platform is never handed to the
 * resolvers underneath, because Expo's own throws for a platform it does not
 * know. Its Babel transformer is wrapped so that a `Platform.select`
 * Expo inlines picks `android` where it has no entry of its own, as it does at
 * run time. Other
 * platforms resolve and transform exactly as before.
 */
export function withRuntimePlatform<Config extends MetroConfigLike>(
  config: Config,
  platform: RuntimePlatform,
): Config {
  const projectRoot = config.projectRoot ?? process.cwd();
  const reactNativeDir = resolveReactNativeDir(projectRoot);
  if (process.env[INTL_LOCALES_ENV] === undefined) {
    const locales = appIntlLocales(projectRoot);
    if (locales !== null) process.env[INTL_LOCALES_ENV] = locales.join(',');
  }
  const upstream = config.resolver?.resolveRequest ?? null;
  const platforms = config.resolver?.platforms ?? ['ios', 'android'];

  const resolveRequest: ResolveRequest = (context, moduleName, requested) => {
    const next = upstream ?? context.resolveRequest;
    if (requested !== platform) return next(context, moduleName, requested);
    if (moduleName === LIST_FOCUS_GUIDE_STYLE_MODULE)
      return { type: 'sourceFile', filePath: LIST_FOCUS_GUIDE_STYLE_FILE };

    const fallback = next(context, moduleName, FALLBACK_PLATFORM);
    if (fallback.type !== 'sourceFile') return fallback;
    const twin = twinOf(fallback.filePath, platform);
    if (twin !== null && twin !== context.originModulePath)
      return { type: 'sourceFile', filePath: twin };
    const override = overrideFor(reactNativeDir, fallback.filePath, platform);
    if (override === null || override === context.originModulePath) return fallback;
    return { type: 'sourceFile', filePath: override };
  };

  const babelTransformerPath = wrapBabelTransformer(
    config.transformer?.babelTransformerPath,
    platform,
  );
  return {
    ...config,
    ...(babelTransformerPath === undefined
      ? {}
      : { transformer: { ...config.transformer, babelTransformerPath } }),
    resolver: {
      ...config.resolver,
      platforms: platforms.includes(platform) ? platforms : [...platforms, platform],
      resolveRequest,
    },
  };
}
