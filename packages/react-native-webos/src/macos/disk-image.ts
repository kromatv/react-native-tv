import { mkdir, rm, symlink } from 'node:fs/promises';
import { basename, join } from 'node:path';
import type { Task } from '../task.ts';

/**
 * Packs the app at `bundle` into a disk image at `target`, beside a link to
 * the Applications folder its user drops it on. `workDir` is replaced.
 */
export async function writeDiskImage(
  task: Task,
  { bundle, workDir }: { readonly bundle: string; readonly workDir: string },
  target: string,
): Promise<void> {
  const name = basename(bundle);
  await rm(workDir, { recursive: true, force: true });
  await mkdir(workDir, { recursive: true });
  // Copies the signature with the files.
  await task.run(['ditto', bundle, join(workDir, name)]);
  await symlink('/Applications', join(workDir, 'Applications'));
  const volume = basename(name, '.app');
  const image = ['-volname', volume, '-srcfolder', workDir, '-format', 'ULMO', '-ov', target];
  await task.run(['hdiutil', 'create', ...image]);
}
