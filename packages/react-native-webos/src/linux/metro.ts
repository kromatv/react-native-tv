import {
  LINUX_PLATFORM,
  withRuntimePlatform,
  type MetroConfigLike,
} from '../metro/runtime-platform.ts';

/** Teaches a Metro config the `linux` platform: a computer on a television, or a Steam Deck. */
export function withLinux<Config extends MetroConfigLike>(config: Config): Config {
  return withRuntimePlatform(config, LINUX_PLATFORM);
}

export { withLinux as withTvPlatform };
