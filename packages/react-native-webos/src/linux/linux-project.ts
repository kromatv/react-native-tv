import { join } from 'node:path';
import { openExpoApp, type ExpoApp } from '../app/expo-app.ts';
import {
  resolveSettings,
  windowConfig,
  type ComputerAppConfig,
} from '../computer/computer-settings.ts';
import { LINUX_PLATFORM } from '../metro/runtime-platform.ts';
import type { WindowConfig } from '../package/runtime-config.ts';
import { LINUX_PLUGIN, type SteamArtwork } from './linux-settings.ts';

/** Everything the Linux app is built from, defaults applied. */
export interface LinuxAppConfig extends ComputerAppConfig {
  /** Where the app looks for its next version; without it, it never does. */
  readonly feed: string | undefined;
  readonly steam: SteamArtwork;
  /** Its window on a desktop; without it, the app fills the screen. */
  readonly window: WindowConfig | undefined;
}

/** An Expo app and its Linux settings. */
export interface LinuxProject extends ExpoApp {
  readonly config: LinuxAppConfig;
  /** The app's generated `linux/`. */
  readonly linuxDir: string;
}

/** Resolves the Linux settings in `expo`, the Expo config of the app at `root`. */
export function resolveLinuxConfig(root: string, expo: unknown): LinuxAppConfig {
  const { config, settings } = resolveSettings(LINUX_PLUGIN, root, expo);
  return {
    ...config,
    feed: settings.updates,
    steam: settings.steam ?? {},
    window: settings.window && windowConfig(config.title, settings.window),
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
