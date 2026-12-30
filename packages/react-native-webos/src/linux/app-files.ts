import { join } from 'node:path';
import { fileTitle } from '../computer/file-title.ts';
import { fillTemplate, type TemplateValues } from '../computer/fill-template.ts';
import { RUNTIME_DIR } from '../package-paths.ts';
import type { LinuxAppConfig } from './linux-project.ts';

/** The scripts and desktop entries an app is started, installed and updated by. */
export const APP_FILES_DIR = join(RUNTIME_DIR, 'linux', 'app');

/** The name the app's file is installed under. */
export function installedFile(config: LinuxAppConfig): string {
  return `${fileTitle(config)}.AppImage`;
}

/** The variables every script of the app reads. */
export function appEnvironment(config: LinuxAppConfig): string {
  const variables = {
    APP_ID: config.packageId,
    APP_NAME: config.title,
    APP_FILE: installedFile(config),
    APP_UPDATES: config.feed ?? '',
    APP_INSTALLER: config.installer === undefined ? '' : 'yes',
  };
  return Object.entries(variables)
    .map(([name, value]) => `export ${name}='${value}'\n`)
    .join('');
}

/** Writes the app file `name` to `target` with `values` in it. */
export function writeFilled(
  name: string,
  target: string,
  values: TemplateValues,
  mode = 0o644,
): Promise<void> {
  return fillTemplate(join(APP_FILES_DIR, name), target, values, mode);
}
