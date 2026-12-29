import { createReadStream, createWriteStream } from 'node:fs';
import { chmod, rm } from 'node:fs/promises';
import { join } from 'node:path';
import { pipeline } from 'node:stream/promises';
import { cacheDir } from '../cache-dir.ts';
import { RUNTIME_DIR } from '../package-paths.ts';
import { archiveFileName, pinsIn } from '../runtime/dependencies.ts';
import { downloadVerified } from '../runtime/download.ts';
import type { Task } from '../task.ts';

const PINS_FILE = join(RUNTIME_DIR, 'linux', 'dependencies.json');
const LOADER = 'appimage-runtime';

async function appImageLoader(): Promise<string> {
  const pin = pinsIn(PINS_FILE)[LOADER];
  if (pin === undefined) throw new Error(`${PINS_FILE} pins no ${LOADER}`);
  const file = join(cacheDir(), 'downloads', LOADER, archiveFileName(pin.version, pin));
  await downloadVerified(pin.url, pin.sha256, file);
  return file;
}

/**
 * Packs the app directory `dir` into one file at `target` that mounts itself
 * and runs its `AppRun`: AppImage's type 2 loader, then a SquashFS image. The
 * same directory always gives the same bytes.
 */
export async function writeAppImage(task: Task, dir: string, target: string): Promise<void> {
  const loader = await appImageLoader();
  const image = `${target}.squashfs`;
  await rm(image, { force: true });
  await task.run([
    'mksquashfs',
    dir,
    image,
    '-comp',
    'zstd',
    '-Xcompression-level',
    '19',
    '-root-owned',
    '-noappend',
    '-no-xattrs',
    '-mkfs-time',
    '0',
    '-all-time',
    '0',
    '-no-progress',
  ]);
  await pipeline(createReadStream(loader), createWriteStream(target));
  await pipeline(createReadStream(image), createWriteStream(target, { flags: 'a' }));
  await chmod(target, 0o755);
  await rm(image);
}
