import { mkdir, rm, writeFile } from 'node:fs/promises';
import { join } from 'node:path';
import { iconPng, readAppIcon } from '../computer/app-icon.ts';
import type { Task } from '../task.ts';
import type { MacosProject } from './macos-project.ts';
import { MACOS_PLUGIN } from './macos-settings.ts';

const SIZES = [16, 32, 128, 256, 512] as const;

/** Writes the app's icon to `target`, an `.icns` with a picture for each size a Mac shows. */
export async function writeIconFile(
  task: Task,
  { root, config, macosDir }: MacosProject,
  target: string,
): Promise<void> {
  const icon = await readAppIcon(root, config.icon, MACOS_PLUGIN.hint);
  const pictures = join(macosDir, 'build', 'app.iconset');
  await rm(pictures, { recursive: true, force: true });
  await mkdir(pictures, { recursive: true });
  for (const size of SIZES) {
    await writeFile(join(pictures, `icon_${size}x${size}.png`), iconPng(icon, size));
    await writeFile(join(pictures, `icon_${size}x${size}@2x.png`), iconPng(icon, size * 2));
  }
  await task.run(['iconutil', '--convert', 'icns', '--output', target, pictures]);
}
