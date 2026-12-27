import { spawnSync } from 'node:child_process';
import { existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { isLocked, withLock } from './build-lock.ts';

let dir: string;
let lock: string;

beforeEach(() => {
  dir = mkdtempSync(join(tmpdir(), 'rn-webos-lock-'));
  lock = join(dir, 'builds', 'a.lock');
});

afterEach(() => {
  rmSync(dir, { recursive: true, force: true });
});

describe('withLock', () => {
  it('holds the lock while the work runs, and frees it when it fails', async () => {
    const work = async () => {
      expect(isLocked(lock)).toBe(true);
      throw new Error('no compiler');
    };

    await expect(withLock(lock, vi.fn(), work)).rejects.toThrow('no compiler');
    expect(existsSync(lock)).toBe(false);
  });

  it('waits for the process that holds it, and says so once', async () => {
    const onWait = vi.fn(() => {
      setTimeout(() => finish(), 300);
    });
    let finish = () => undefined;
    const first = withLock(
      lock,
      vi.fn(),
      () => new Promise<void>((done) => (finish = () => void done())),
    );

    await withLock(lock, onWait, async () => undefined);
    await first;

    expect(onWait).toHaveBeenCalledOnce();
  });

  it('takes over the lock a process left behind', async () => {
    await withLock(lock, vi.fn(), async () => undefined);
    writeFileSync(lock, String(spawnSync('true').pid));
    const onWait = vi.fn();

    const holder = await withLock(lock, onWait, async () => readFileSync(lock, 'utf8'));

    expect(holder).toBe(String(process.pid));
    expect(onWait).not.toHaveBeenCalled();
  });
});
