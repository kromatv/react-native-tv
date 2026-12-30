import { join } from 'node:path';
import { openExpoApp, type ExpoApp } from '../app/expo-app.ts';
import {
  resolveSettings,
  windowConfig,
  type ComputerAppConfig,
} from '../computer/computer-settings.ts';
import { updatesConfig } from '../computer/updates.ts';
import { MACOS_PLATFORM } from '../metro/runtime-platform.ts';
import type { UpdatesConfig, WindowConfig } from '../package/runtime-config.ts';
import { MACOS_PLUGIN } from './macos-settings.ts';
import type { PropertyListValue } from './property-list.ts';

/** Everything the Mac app is built from, defaults applied. */
export interface MacosAppConfig extends ComputerAppConfig {
  readonly window: WindowConfig;
  readonly updates: UpdatesConfig | undefined;
  /** What the app adds to its `Info.plist`. */
  readonly infoPlist: Readonly<Record<string, PropertyListValue>>;
}

/** An Expo app and its Mac settings. */
export interface MacosProject extends ExpoApp {
  readonly config: MacosAppConfig;
  /** The app's generated `macos/`. */
  readonly macosDir: string;
}

/** Resolves the Mac settings in `expo`, the Expo config of the app at `root`. */
export function resolveMacosConfig(root: string, expo: unknown): MacosAppConfig {
  const { config, settings } = resolveSettings(MACOS_PLUGIN, root, expo);
  return {
    ...config,
    window: windowConfig(config.title, settings.window),
    updates: updatesConfig(settings.updates, config.version, MACOS_PLUGIN.hint),
    infoPlist: settings.infoPlist ?? {},
  };
}

/** Reads the Expo app at `root` for a Mac; `entry` replaces its entry file. */
export function loadMacosProject(root: string, entry?: string): MacosProject {
  const app = openExpoApp({ root, entry, platform: MACOS_PLATFORM, program: 'rn-macos' });
  return {
    ...app,
    config: resolveMacosConfig(app.root, app.config),
    macosDir: join(app.root, 'macos'),
  };
}
