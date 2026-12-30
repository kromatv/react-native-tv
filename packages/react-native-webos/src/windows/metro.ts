import {
  WINDOWS_PLATFORM,
  withRuntimePlatform,
  type MetroConfigLike,
} from '../metro/runtime-platform.ts';

/** Teaches a Metro config the `windows` platform: a computer with Windows. */
export function withWindows<Config extends MetroConfigLike>(config: Config): Config {
  return withRuntimePlatform(config, WINDOWS_PLATFORM);
}

export { withWindows as withTvPlatform };
