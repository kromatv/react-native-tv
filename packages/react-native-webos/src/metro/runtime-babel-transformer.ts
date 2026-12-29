import { createRequire } from 'node:module';
import { sep } from 'node:path';
import { z } from 'zod';
import {
  INTL_LOCALE_DATA_MODULE,
  intlLocaleDataSource,
  parseIntlLocales,
} from './intl-locale-data.ts';
import { INTL_LOCALES_ENV, upstreamTransformerEnv } from './webos-babel-transformer-env.ts';
import { webosAndroidBranchPlugin } from './webos-android-branch.ts';
import { webosListFocusGuidePlugin } from './webos-list-focus-guide.ts';
import { webosPlatformSelectPlugin } from './webos-platform-select.ts';
import type { RuntimePlatform } from './runtime-platform.ts';

const CACHE_VERSION = 'rn-webos-transform-6';

interface TransformArgs {
  readonly filename?: string;
  readonly src?: string;
  readonly options: { readonly platform?: string | null };
  readonly plugins?: readonly unknown[];
  readonly [key: string]: unknown;
}

const callable = <Signature>() => z.custom<Signature>((value) => typeof value === 'function');

const upstreamSchema = z.object({
  transform: callable<(args: TransformArgs) => unknown>(),
  getCacheKey: callable<(...args: unknown[]) => string>().optional(),
});

type Upstream = z.infer<typeof upstreamSchema>;

/** The Babel transformer of a {@link RuntimePlatform}, as Metro calls it. */
export interface RuntimeTransformer {
  /** The app's transform, with this package's plugins for the platform's own bundle. */
  readonly transform: (args: TransformArgs) => unknown;
  /** The app's cache key, changed whenever this wrapper's output does. */
  readonly getCacheKey: (...args: unknown[]) => string;
}

function loadUpstream(platform: RuntimePlatform): Upstream {
  const variable = upstreamTransformerEnv(platform);
  const path = process.env[variable];
  if (path === undefined || path === '') {
    throw new Error(`${variable} is not set: load this transformer through the Metro wrapper`);
  }
  return upstreamSchema.parse(createRequire(import.meta.url)(path));
}

function intlLocales(): string[] {
  return parseIntlLocales(process.env[INTL_LOCALES_ENV]);
}

function sourceOf(args: TransformArgs): string | undefined {
  const filename = args.filename?.split(sep).join('/');
  return filename?.endsWith(INTL_LOCALE_DATA_MODULE)
    ? intlLocaleDataSource(intlLocales())
    : args.src;
}

/**
 * The app's Babel transformer, with {@link webosPlatformSelectPlugin},
 * {@link webosAndroidBranchPlugin} and {@link webosListFocusGuidePlugin} added
 * for a bundle of `platform`, and the Intl locale data module written for the
 * locales `RN_WEBOS_INTL_LOCALES` names. Every other platform goes through it
 * unchanged. Each platform has a module of its own around this, since Metro
 * names a transformer by its path and two wrappers may stand in one chain.
 */
export function runtimeTransformer(platform: RuntimePlatform): RuntimeTransformer {
  const upstream = loadUpstream(platform);
  return {
    transform(args) {
      if (args.options.platform !== platform) return upstream.transform(args);
      return upstream.transform({
        ...args,
        src: sourceOf(args),
        plugins: [
          ...(args.plugins ?? []),
          [webosPlatformSelectPlugin, { platform }],
          webosAndroidBranchPlugin,
          webosListFocusGuidePlugin,
        ],
      });
    },
    getCacheKey(...args) {
      return `${upstream.getCacheKey?.(...args) ?? ''}$${CACHE_VERSION}$${intlLocales().join(',')}`;
    },
  };
}
