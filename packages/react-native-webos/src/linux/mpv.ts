import { createHash } from 'node:crypto';
import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { copyFile, cp, mkdir, rename, rm, symlink } from 'node:fs/promises';
import { join } from 'node:path';
import { cacheDir } from '../cache-dir.ts';
import { RUNTIME_DIR } from '../package-paths.ts';
import { archiveFileName, pinnedDependency, pinsIn } from '../runtime/dependencies.ts';
import { downloadVerified } from '../runtime/download.ts';
import type { Task } from '../task.ts';

/** The player's library, as the runtime opens it. */
export const MPV_LIBRARY = 'libmpv.so.2';

/** A built libmpv: the library, and the licences of all it holds, a directory for each. */
export interface MpvBuild {
  readonly library: string;
  readonly licenses: string;
}

const RECIPE_DIR = join(RUNTIME_DIR, 'linux', 'mpv');
const SOURCES_FILE = join(RECIPE_DIR, 'sources.json');
const TLS_PIN = 'mbedtls';

function recipeKey(): string {
  const hash = createHash('sha256').update(JSON.stringify(pinnedDependency(TLS_PIN)));
  for (const name of readdirSync(RECIPE_DIR).sort((a, b) => a.localeCompare(b))) {
    hash.update(`\0${name}\0`).update(readFileSync(join(RECIPE_DIR, name)));
  }
  return hash.digest('hex').slice(0, 12);
}

async function fetchArchives(dir: string): Promise<void> {
  const pins = { ...pinsIn(SOURCES_FILE), [TLS_PIN]: pinnedDependency(TLS_PIN) };
  await mkdir(dir, { recursive: true });
  await Promise.all(
    Object.entries(pins).map(async ([name, pin]) => {
      const file = join(cacheDir(), 'downloads', name, archiveFileName(name, pin));
      await downloadVerified(pin.url, pin.sha256, file);
      await symlink(file, join(dir, `${name}.tar`));
    }),
  );
}

async function buildLibmpv(
  task: Task,
  root: string,
  { library, licenses }: MpvBuild,
): Promise<void> {
  const build = join(root, 'build');
  const archives = join(build, 'archives');
  const prefix = join(build, 'prefix');
  await rm(build, { recursive: true, force: true });
  task.progress('downloading');
  await fetchArchives(archives);
  await task.run(['bash', join(RECIPE_DIR, 'build.sh'), archives, join(build, 'work'), prefix], {
    onLine: (line) => task.progress(line),
  });
  await cp(join(prefix, 'licenses'), licenses, { recursive: true });
  await copyFile(join(prefix, 'lib', MPV_LIBRARY), `${library}.part`);
  await rename(`${library}.part`, library);
  await rm(build, { recursive: true, force: true });
}

/**
 * Builds libmpv with FFmpeg and what both need inside, from the pinned sources
 * of `runtime/linux/mpv`, once per recipe.
 */
export async function ensureLibmpv(task: Task): Promise<MpvBuild> {
  const root = join(cacheDir(), 'mpv', recipeKey());
  const build = { library: join(root, MPV_LIBRARY), licenses: join(root, 'licenses') };
  if (!existsSync(build.library)) await buildLibmpv(task, root, build);
  return build;
}
