import {
  resolvedFrom,
  tvManifests,
  type TvPlatformPackage,
} from '../platforms/tv-platform-packages.ts';
import { TVOS_BLOCK, TvPropsError, type TvProps } from './tv-props.ts';

/** react-native-tvos' config plugin, which sets an Expo app up for Apple TV and Android TV. */
export const TVOS_PLUGIN = '@react-native-tvos/config-tv';

/** One entry of `expo.plugins`: a plugin's name, or its file, and its props. */
export type PluginEntry = readonly [plugin: string, props: Readonly<Record<string, unknown>>];

/** The entries the plugin's props stand for. */
export interface TvPluginEntries {
  /** The entry of each TV platform package, which its own command reads its settings from. */
  readonly platforms: readonly PluginEntry[];
  /** The entry of react-native-tvos' plugin, when the app has it and does not list it itself. */
  readonly tvos: PluginEntry | null;
  /** Those entries as Expo applies them: by name, or by the plugin's file when the app cannot reach the package. */
  readonly applied: readonly PluginEntry[];
}

/**
 * What Expo resolves the config plugin of the package `name` from: `plugin`
 * when the app at `manifests[0]` reaches the package, else the plugin's file.
 */
function pluginReference(
  manifests: readonly string[],
  name: string,
  plugin: string = name,
): string | null {
  const found = resolvedFrom(manifests, `${name}/package.json`);
  if (found === null) return null;
  if (found.from === manifests[0]) return plugin;
  const file = plugin === name ? `${name}/app.plugin.js` : plugin;
  return resolvedFrom([found.from], file)?.file ?? null;
}

function tvosEntry(
  installed: boolean,
  props: TvProps,
  listed: ReadonlySet<string>,
): PluginEntry | null {
  const block = props.blocks.get(TVOS_BLOCK);
  if (listed.has(TVOS_PLUGIN)) {
    if (block === undefined) return null;
    throw new TvPropsError(
      `"${TVOS_BLOCK}" and the app's own ${TVOS_PLUGIN} entry both configure Apple TV and Android TV: keep one`,
    );
  }
  if (installed) return [TVOS_PLUGIN, { isTV: true, ...block }];
  if (block === undefined) return null;
  throw new TvPropsError(`"${TVOS_BLOCK}" needs ${TVOS_PLUGIN}: install it`);
}

function platformEntry(
  { plugin, platform }: TvPlatformPackage & { readonly platform: string },
  props: TvProps,
  listed: ReadonlySet<string>,
): PluginEntry | null {
  const block = props.blocks.get(platform);
  if (listed.has(plugin)) {
    if (block === undefined) return null;
    throw new TvPropsError(
      `"${platform}" and the app's own ${plugin} entry both configure ${platform}: keep one`,
    );
  }
  if (block === undefined && props.shared.package === undefined) return null;
  return [plugin, { ...props.shared, ...block }];
}

/**
 * The plugin entries the props stand for, in the app at `projectRoot`: one per
 * TV platform package that names its platform, from the shared fields and the
 * block under that name, and react-native-tvos' plugin with `isTV` on. A
 * platform the app lists itself is left to that entry.
 */
export function tvPluginEntries(
  projectRoot: string,
  props: TvProps,
  packages: readonly TvPlatformPackage[],
  listed: ReadonlySet<string>,
): TvPluginEntries {
  const manifests = tvManifests(projectRoot);
  const named = packages.flatMap((entry) =>
    entry.platform === null ? [] : [{ ...entry, platform: entry.platform }],
  );
  const known = new Set([TVOS_BLOCK, ...named.map(({ platform }) => platform)]);
  for (const key of props.blocks.keys()) {
    if (known.has(key)) continue;
    const platforms = [...known].sort((first, second) => first.localeCompare(second)).join(', ');
    throw new TvPropsError(`"${key}" is no TV platform this app depends on. It has ${platforms}`);
  }
  const chosen = named.flatMap((platform) => {
    const entry = platformEntry(platform, props, listed);
    return entry === null ? [] : [{ platform, entry }];
  });
  const platforms = chosen.map(({ entry }) => entry);
  const tvosReference = pluginReference(manifests, TVOS_PLUGIN);
  const tvos = tvosEntry(tvosReference !== null, props, listed);
  return {
    platforms,
    tvos,
    applied: [
      ...chosen.map(
        ({ platform: { name, plugin }, entry }) =>
          [pluginReference(manifests, name, plugin) ?? plugin, entry[1]] as const,
      ),
      ...(tvos === null || tvosReference === null ? [] : [[tvosReference, tvos[1]] as const]),
    ],
  };
}
