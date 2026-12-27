import { mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { dirname } from 'node:path';
import { setTimeout as sleep } from 'node:timers/promises';
import { z } from 'zod';

const POLL_MS = 250;

const errorSchema = z.object({ code: z.string() });

function hasCode(error: unknown, code: string): boolean {
  const parsed = errorSchema.safeParse(error);
  return parsed.success && parsed.data.code === code;
}

function isAlive(pid: number): boolean {
  try {
    process.kill(pid, 0);
    return true;
  } catch (error) {
    return hasCode(error, 'EPERM');
  }
}

function heldByLiveProcess(path: string): boolean {
  try {
    const pid = Number(readFileSync(path, 'utf8'));
    return Number.isInteger(pid) && pid > 0 && isAlive(pid);
  } catch {
    return false;
  }
}

/** Takes the lock file at `path` for this process, unless a running one holds it. */
function tryLock(path: string): boolean {
  if (heldByLiveProcess(path)) return false;
  rmSync(path, { force: true });
  try {
    writeFileSync(path, String(process.pid), { flag: 'wx' });
    return true;
  } catch (error) {
    if (hasCode(error, 'EEXIST')) return false;
    throw error;
  }
}

/** Whether a running process holds the lock file at `path`. */
export function isLocked(path: string): boolean {
  return heldByLiveProcess(path);
}

/**
 * Runs `work` while this process holds the lock file at `path`, once the
 * process that holds it is done, and calls `onWait` when there is one. A lock
 * its process left behind is taken over.
 */
export async function withLock<Result>(
  path: string,
  onWait: () => void,
  work: () => Promise<Result>,
): Promise<Result> {
  mkdirSync(dirname(path), { recursive: true });
  let waited = false;
  while (!tryLock(path)) {
    if (!waited) onWait();
    waited = true;
    await sleep(POLL_MS);
  }
  try {
    return await work();
  } finally {
    rmSync(path, { force: true });
  }
}
