import { readFile, writeFile } from 'node:fs/promises';
import { join } from 'node:path';
import { RUNTIME_DIR } from '../package-paths.ts';
import type { LinuxAppConfig } from './linux-project.ts';

/** The scripts and desktop entries an app is started, installed and updated by. */
export const APP_FILES_DIR = join(RUNTIME_DIR, 'linux', 'app');

const PLACEHOLDER = /@([A-Z]+)@/g;

/** The app's title as a file name. */
export function fileTitle(config: LinuxAppConfig): string {
  return config.title.replaceAll(' ', '-');
}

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
    APP_UPDATES: config.updates ?? '',
  };
  return Object.entries(variables)
    .map(([name, value]) => `export ${name}='${value}'\n`)
    .join('');
}

/** Replaces each `@NAME@` of `template` that `values` names, and leaves the others. */
export function filled(template: string, values: Readonly<Record<string, string>>): string {
  return template.replace(PLACEHOLDER, (placeholder, name: string) => values[name] ?? placeholder);
}

/** Writes the app file `name` to `target` with `values` in it. */
export async function writeFilled(
  name: string,
  target: string,
  values: Readonly<Record<string, string>>,
  mode = 0o644,
): Promise<void> {
  const template = await readFile(join(APP_FILES_DIR, name), 'utf8');
  await writeFile(target, filled(template, values), { mode });
}
