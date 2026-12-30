import {
  MACOS_PLATFORM,
  withRuntimePlatform,
  type MetroConfigLike,
} from '../metro/runtime-platform.ts';

/** Teaches a Metro config the `macos` platform: a Mac. */
export function withMacos<Config extends MetroConfigLike>(config: Config): Config {
  return withRuntimePlatform(config, MACOS_PLATFORM);
}

export { withMacos as withTvPlatform };
