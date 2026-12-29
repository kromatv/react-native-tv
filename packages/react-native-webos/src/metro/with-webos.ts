import { WEBOS_PLATFORM, withRuntimePlatform, type MetroConfigLike } from './runtime-platform.ts';

export { FALLBACK_PLATFORM, WEBOS_PLATFORM, type MetroConfigLike } from './runtime-platform.ts';

/** Teaches a Metro config the `webos` platform: {@link withRuntimePlatform} for an LG TV. */
export function withWebOS<Config extends MetroConfigLike>(config: Config): Config {
  return withRuntimePlatform(config, WEBOS_PLATFORM);
}
