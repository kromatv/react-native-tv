/** What `Platform.select` takes: a value per platform, `native`, and `default`. */
export interface PlatformSelectSpec<T> {
  readonly android?: T;
  readonly native?: T;
  readonly default?: T;
  readonly [platform: string]: T | undefined;
}

/**
 * `Platform.select` on `os`: its own entry, else `android`'s, since the bundle
 * runs React Native's Android sources, else `native`, else `default`. An entry
 * counts when its key is present, as in React Native.
 */
export function selectFor<T>(os: string, spec: PlatformSelectSpec<T>): T | undefined {
  const key = [os, 'android', 'native', 'default'].find((candidate) => candidate in spec);
  return key === undefined ? undefined : spec[key];
}
