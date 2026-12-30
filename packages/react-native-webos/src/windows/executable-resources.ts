import { mkdir, writeFile } from 'node:fs/promises';
import { join } from 'node:path';
import { readAppIcon } from '../computer/app-icon.ts';
import { fillTemplate } from '../computer/fill-template.ts';
import { RUNTIME_DIR } from '../package-paths.ts';
import { icoFile } from './icon-file.ts';
import type { WindowsProject } from './windows-project.ts';
import { WINDOWS_PLUGIN } from './windows-settings.ts';

const TEMPLATE = join(RUNTIME_DIR, 'windows', 'app', 'app.rc');
const VERSION_PARTS = 4;
const LARGEST_PART = 65_535;

/** What an executable carries for Windows to show: its icon, and the script that names it. */
export interface ExecutableResources {
  readonly script: string;
  readonly icon: string;
}

/** An app's version as the four numbers Windows compares, `1.2.3-7` as `1,2,3,0`. */
export function versionNumbers(version: string): string {
  const [release = ''] = version.split(/[-+]/);
  const parts = release
    .split('.')
    .map((part) => Math.min(Number.parseInt(part, 10) || 0, LARGEST_PART));
  return Array.from({ length: VERSION_PARTS }, (_, index) => parts[index] ?? 0).join(',');
}

// A resource script is read in the code page of the computer that compiles it.
const escaped = (text: string) =>
  text.replaceAll(
    /[^ -~]/g,
    (letter) => String.raw`\x${(letter.codePointAt(0) ?? 0).toString(16).padStart(4, '0')}`,
  );

/** Writes the resources of the app's executable to `dir`: its icon, name and version. */
export async function writeExecutableResources(
  { root, config }: WindowsProject,
  dir: string,
): Promise<ExecutableResources> {
  const icon = join(dir, 'app.ico');
  const script = join(dir, 'app.rc');
  await mkdir(dir, { recursive: true });
  await writeFile(icon, icoFile(await readAppIcon(root, config.icon, WINDOWS_PLUGIN.hint)));
  await fillTemplate(TEMPLATE, script, {
    ICON: icon,
    NAME: escaped(config.title),
    NUMBERS: versionNumbers(config.version),
    VERSION: config.version,
  });
  return { script, icon };
}
