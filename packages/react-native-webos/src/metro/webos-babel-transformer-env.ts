import type { RuntimePlatform } from './runtime-platform.ts';

/** Where the Metro wrapper of `platform` leaves the transformer it wraps for the Metro workers. */
export function upstreamTransformerEnv(platform: RuntimePlatform): string {
  return `RN_${platform.toUpperCase()}_UPSTREAM_BABEL_TRANSFORMER`;
}

/** {@link upstreamTransformerEnv} of `webos`. */
export const UPSTREAM_TRANSFORMER_ENV = upstreamTransformerEnv('webos');

/** The locales `rn-webos` bundles Intl data for, comma separated, read by the transformer. */
export const INTL_LOCALES_ENV = 'RN_WEBOS_INTL_LOCALES';
