import { join } from 'node:path';
import { isWebOSPluginEntry } from '../config/plugin-entry.ts';
import { resolveWebOSConfig, type WebOSAppConfig } from '../config/webos-config.ts';
import { WEBOS_PLATFORM } from '../metro/runtime-platform.ts';
import { openExpoApp, type ExpoApp } from './expo-app.ts';

/** An Expo app, read once and shared by every step that builds it. */
export interface AppProject extends ExpoApp {
  readonly config: WebOSAppConfig;
  readonly webosDir: string;
}

/**
 * Reads the Expo app at `root`: its config, entry file and native packages.
 * `entry`, an absolute path, replaces the entry Expo resolves from the app.
 */
export function loadAppProject(root: string, entry?: string): AppProject {
  const app = openExpoApp({ root, entry, platform: WEBOS_PLATFORM, program: 'rn-webos' });
  return {
    ...app,
    config: resolveWebOSConfig(app.config, (name) => isWebOSPluginEntry(app.root, name)),
    webosDir: join(app.root, 'webos'),
  };
}
