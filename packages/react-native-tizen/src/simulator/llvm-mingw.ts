import { existsSync } from 'node:fs';
import { mkdir, rename, rm } from 'node:fs/promises';
import { join } from 'node:path';
import { cacheDir } from '../cache-dir.ts';
import { FixableError } from '../errors.ts';
import { downloadVerified } from '../runtime/download.ts';
import type { Task } from '../task.ts';

const VERSION = '20260922';
const DIRECTORY = `llvm-mingw-${VERSION}-ucrt-ubuntu-22.04-x86_64`;
const URL = `https://github.com/mstorsjo/llvm-mingw/releases/download/${VERSION}/${DIRECTORY}.tar.xz`;
const SHA256 = 'bb7bb7654b33d5aa8712acb837c963b2e0c56352560c76105270a3268c665c21';

function toolchainDir(): string {
  return join(cacheDir(), 'llvm-mingw', VERSION);
}

/** Where the `llvm-strip` that reads Windows executables is, once {@link ensureLlvmMingw} ran. */
export function mingwStrip(): string {
  return join(toolchainDir(), 'bin', 'llvm-strip');
}

/**
 * Downloads llvm-mingw, the compiler and headers a Windows runtime is built
 * with, once, and returns the directory it is in.
 */
export async function ensureLlvmMingw(task: Task): Promise<string> {
  const dir = toolchainDir();
  if (existsSync(dir)) return dir;
  if (process.platform !== 'linux' || process.arch !== 'x64') {
    throw new FixableError(
      'The runtime for Windows is compiled on x86-64 Linux',
      'Run this on such a computer, a CI runner or WSL.',
    );
  }
  const archive = join(cacheDir(), 'downloads', 'llvm-mingw', `${DIRECTORY}.tar.xz`);
  task.progress('downloading the compiler for Windows');
  await downloadVerified(URL, SHA256, archive);
  const staging = `${dir}.staging-${process.pid}`;
  try {
    await mkdir(staging, { recursive: true });
    await task.run(['tar', '-xJf', archive, '-C', staging, '--strip-components=1']);
    await rename(staging, dir);
  } finally {
    await rm(staging, { recursive: true, force: true });
  }
  return dir;
}
