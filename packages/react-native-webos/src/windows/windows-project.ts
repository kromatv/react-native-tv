import { join } from 'node:path';
import { openExpoApp, type ExpoApp } from '../app/expo-app.ts';
import { resolveSettings, type ComputerAppConfig } from '../computer/computer-settings.ts';
import { FixableError } from '../errors.ts';
import { WINDOWS_PLATFORM } from '../metro/runtime-platform.ts';
import type { UpdatesConfig, WindowConfig } from '../package/runtime-config.ts';
import { WINDOWS_PLUGIN } from './windows-settings.ts';

const SEMANTIC_VERSION = /^\d+\.\d+\.\d+(-[0-9A-Za-z-]+(\.[0-9A-Za-z-]+)*)?(\+[0-9A-Za-z.-]+)?$/;
const WINDOW = { width: 1280, height: 800, minWidth: 960, minHeight: 600 };

/** Everything the Windows app is built from, defaults applied. */
export interface WindowsAppConfig extends ComputerAppConfig {
  readonly window: WindowConfig;
  readonly updates: UpdatesConfig | undefined;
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
  const { version } = config;
  if (settings.updates !== undefined && !SEMANTIC_VERSION.test(version)) {
    throw new FixableError(
      `An app that updates itself needs a version such as 1.2.3 or 1.2.3-beta.4, not ${version}`,
      WINDOWS_PLUGIN.hint,
    );
  }
  return {
    ...config,
    window: { title: config.title, ...WINDOW, ...settings.window },
    updates: settings.updates && { ...settings.updates, version },
  };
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
