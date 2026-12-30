import { createHash } from 'node:crypto';
import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { copyFile, cp, mkdir, rename, rm, symlink } from 'node:fs/promises';
import { join } from 'node:path';
import { cacheDir } from '../cache-dir.ts';
import { RUNTIME_DIR } from '../package-paths.ts';
import {
  archiveFileName,
  pinnedDependency,
  pinsIn,
  type PinnedDependency,
} from '../runtime/dependencies.ts';
import { downloadVerified } from '../runtime/download.ts';
import { ensureLlvmMingw } from '../simulator/llvm-mingw.ts';
import type { Task } from '../task.ts';

/** The player's library on each computer it is built for, as the runtime opens it. */
export const MPV_LIBRARY = {
  linux: 'libmpv.so.2',
  macos: 'libmpv.2.dylib',
  windows: 'libmpv-2.dll',
} as const;

/** A computer libmpv is built for. */
export type MpvTarget = keyof typeof MPV_LIBRARY;

/** A built libmpv: the library, and the licences of all it holds, a directory for each. */
export interface MpvBuild {
  readonly library: string;
  readonly licenses: string;
}

const RECIPE_DIR = join(RUNTIME_DIR, 'mpv');
const WINDOWS_PINS_FILE = join(RUNTIME_DIR, 'windows', 'dependencies.json');
const BUILT_IN = { linux: 'lib', macos: 'lib', windows: 'bin' } as const;

type Pins = Readonly<Record<string, PinnedDependency>>;

function pinsFor(target: MpvTarget): Pins {
  const pins = {
    ...pinsIn(join(RECIPE_DIR, 'sources.json')),
    mbedtls: pinnedDependency('mbedtls'),
    fast_float: pinnedDependency('fast_float'),
  };
  if (target === 'linux') return pins;
  // SDL carries the headers of ANGLE.
  if (target === 'macos') return { ...pins, sdl: pinnedDependency('sdl') };
  const { zlib } = pinsIn(WINDOWS_PINS_FILE);
  if (zlib === undefined) throw new Error(`${WINDOWS_PINS_FILE} pins no zlib`);
  return { ...pins, zlib, sdl: pinnedDependency('sdl') };
}

function recipeKey(target: MpvTarget, pins: Pins): string {
  const hash = createHash('sha256').update(target).update(JSON.stringify(pins));
  if (target === 'linux') hash.update(readFileSync(join(RUNTIME_DIR, 'linux', 'older_glibc.c')));
  for (const name of readdirSync(RECIPE_DIR).sort((a, b) => a.localeCompare(b))) {
    hash.update(`\0${name}\0`).update(readFileSync(join(RECIPE_DIR, name)));
  }
  return hash.digest('hex').slice(0, 12);
}

async function fetchArchives(pins: Pins, dir: string): Promise<void> {
  await mkdir(dir, { recursive: true });
  await Promise.all(
    Object.entries(pins).map(async ([name, pin]) => {
      const file = join(cacheDir(), 'downloads', name, archiveFileName(name, pin));
      await downloadVerified(pin.url, pin.sha256, file);
      await symlink(file, join(dir, `${name}.tar`));
    }),
  );
}

async function buildEnvironment(task: Task, target: MpvTarget): Promise<NodeJS.ProcessEnv> {
  if (target !== 'windows') return process.env;
  return { ...process.env, LLVM_MINGW_DIR: await ensureLlvmMingw(task) };
}

async function buildLibmpv(
  task: Task,
  target: MpvTarget,
  root: string,
  { library, licenses }: MpvBuild,
): Promise<void> {
  const build = join(root, 'build');
  const archives = join(build, 'archives');
  const prefix = join(build, 'prefix');
  const recipe = [join(RECIPE_DIR, 'build.sh'), target, archives, join(build, 'work'), prefix];
  await rm(build, { recursive: true, force: true });
  const env = await buildEnvironment(task, target);
  task.progress('downloading');
  await fetchArchives(pinsFor(target), archives);
  await task.run(['bash', ...recipe], { env, onLine: (line) => task.progress(line) });
  await cp(join(prefix, 'licenses'), licenses, { recursive: true });
  await copyFile(join(prefix, BUILT_IN[target], MPV_LIBRARY[target]), `${library}.part`);
  await rename(`${library}.part`, library);
  await rm(build, { recursive: true, force: true });
}

/**
 * Builds libmpv for `target` with FFmpeg and what both need inside, from the
 * pinned sources of `runtime/mpv`, once per recipe.
 */
export async function ensureLibmpv(task: Task, target: MpvTarget): Promise<MpvBuild> {
  const root = join(cacheDir(), 'mpv', recipeKey(target, pinsFor(target)));
  const build = { library: join(root, MPV_LIBRARY[target]), licenses: join(root, 'licenses') };
  if (!existsSync(build.library)) await buildLibmpv(task, target, root, build);
  return build;
}
