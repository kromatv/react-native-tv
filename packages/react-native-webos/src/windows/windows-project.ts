import { join } from 'node:path';
import { openExpoApp, type ExpoApp } from '../app/expo-app.ts';
import { resolveSettings, type ComputerAppConfig } from '../computer/computer-settings.ts';
import { WINDOWS_PLATFORM } from '../metro/runtime-platform.ts';
import type { WindowConfig } from '../package/runtime-config.ts';
import { WINDOWS_PLUGIN } from './windows-settings.ts';

const WINDOW = { width: 1280, height: 800, minWidth: 960, minHeight: 600 };

/** Everything the Windows app is built from, defaults applied. */
export interface WindowsAppConfig extends ComputerAppConfig {
  readonly window: WindowConfig;
}

/** An Expo app and its Windows settings. */
export interface WindowsProject extends ExpoApp {
  readonly config: WindowsAppConfig;
  /** The app's generated `windows/`. */
  readonly windowsDir: string;
}

/** Resolves the Windows settings in `expo`, the Expo config of the app at `root`. */
export function resolveWindowsConfig(root: string, expo: unknown): WindowsAppConfig {
  const { config, settings } = resolveSettings(WINDOWS_PLUGIN, root, expo);
  return { ...config, window: { title: config.title, ...WINDOW, ...settings.window } };
}

/** Reads the Expo app at `root` for a Windows computer; `entry` replaces its entry file. */
export function loadWindowsProject(root: string, entry?: string): WindowsProject {
  const app = openExpoApp({ root, entry, platform: WINDOWS_PLATFORM, program: 'rn-windows' });
  return {
    ...app,
    config: resolveWindowsConfig(app.root, app.config),
    windowsDir: join(app.root, 'windows'),
  };
}
