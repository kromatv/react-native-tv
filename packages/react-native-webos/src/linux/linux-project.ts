import { join } from 'node:path';
import { z } from 'zod';
import { openExpoApp, type ExpoApp } from '../app/expo-app.ts';
import { pngPathSchema } from '../config/webos-config.ts';
import { pluginProps } from '../config/webos-settings.ts';
import { FixableError } from '../errors.ts';
import { DEFAULT_INTL_LOCALES } from '../metro/intl-locale-data.ts';
import { LINUX_PLATFORM } from '../metro/runtime-platform.ts';
import {
  describeIssues,
  isLinuxPluginEntry,
  LINUX_PLUGIN,
  linuxSettingsSchema,
  linuxTitleSchema,
  linuxVersionSchema,
  PLUGIN_WHERE,
  type SteamArtwork,
} from './linux-settings.ts';

const CONFIG_HINT = 'Fix app.json. Every field is described in docs/linux.md, under Settings.';

const expoSchema = z.object({
  name: linuxTitleSchema,
  version: linuxVersionSchema.default('1.0.0'),
  icon: pngPathSchema.optional(),
  plugins: z.unknown().optional(),
});

/** Everything the Linux app is built from, defaults applied. */
export interface LinuxAppConfig {
  /** The app id, which names its data directory and its menu entry. */
  readonly packageId: string;
  readonly title: string;
  readonly version: string;
  /** A PNG, relative to the app. */
  readonly icon: string | undefined;
  /** The locales `Intl` formats in, besides the root locale ICU always keeps. */
  readonly locales: readonly string[];
  /** Where the app looks for its next version; without it, it never does. */
  readonly updates: string | undefined;
  readonly steam: SteamArtwork;
}

/** An Expo app and its Linux settings. */
export interface LinuxProject extends ExpoApp {
  readonly config: LinuxAppConfig;
  /** The app's generated `linux/`. */
  readonly linuxDir: string;
}

/**
 * Resolves the Linux settings in `expo`, the Expo config of the app at `root`,
 * against its Expo-wide fields. A {@link FixableError} names every bad field.
 */
export function resolveLinuxConfig(root: string, expo: unknown): LinuxAppConfig {
  const base = expoSchema.safeParse(expo);
  if (!base.success) throw new FixableError(describeIssues(base.error, 'expo'), CONFIG_HINT);
  const props = pluginProps(base.data.plugins, (name) => isLinuxPluginEntry(root, name));
  if (props === undefined) {
    throw new FixableError(
      `The app has no Linux settings: add ["${LINUX_PLUGIN}", { "package": "com.example.myapp" }] to expo.plugins`,
      CONFIG_HINT,
    );
  }
  const linux = linuxSettingsSchema.safeParse(props);
  if (!linux.success)
    throw new FixableError(describeIssues(linux.error, PLUGIN_WHERE), CONFIG_HINT);
  return {
    packageId: linux.data.package,
    title: linux.data.title ?? base.data.name,
    version: linux.data.version ?? base.data.version,
    icon: linux.data.icon ?? base.data.icon,
    locales: [...new Set(linux.data.locales ?? DEFAULT_INTL_LOCALES)],
    updates: linux.data.updates,
    steam: linux.data.steam ?? {},
  };
}

/** Reads the Expo app at `root` for a Linux computer; `entry` replaces its entry file. */
export function loadLinuxProject(root: string, entry?: string): LinuxProject {
  const app = openExpoApp({ root, entry, platform: LINUX_PLATFORM, program: 'rn-linux' });
  return {
    ...app,
    config: resolveLinuxConfig(app.root, app.config),
    linuxDir: join(app.root, 'linux'),
  };
}
