import { existsSync, mkdtempSync, readdirSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { recordingTask } from '../fakes.fixtures.ts';
import { downloadVerified } from '../runtime/download.ts';
import { ensureLlvmMingw, mingwStrip } from './llvm-mingw.ts';

vi.mock('../runtime/download.ts', () => ({ downloadVerified: vi.fn() }));

let cache: string;

function on(platform: NodeJS.Platform, arch: string): void {
  vi.stubGlobal('process', { ...process, platform, arch });
}

beforeEach(() => {
  cache = mkdtempSync(join(tmpdir(), 'rn-webos-mingw-'));
  vi.stubEnv('RN_WEBOS_CACHE_DIR', cache);
});

afterEach(() => {
  rmSync(cache, { recursive: true, force: true });
  vi.clearAllMocks();
  vi.unstubAllEnvs();
  vi.unstubAllGlobals();
});

describe('ensureLlvmMingw', () => {
  it('extracts the pinned toolchain once', async () => {
    on('linux', 'x64');
    const task = recordingTask();

    const dir = await ensureLlvmMingw(task);
    await ensureLlvmMingw(task);

    expect(existsSync(dir)).toBe(true);
    expect(dirname(dirname(mingwStrip()))).toBe(dir);
    expect(task.commands).toHaveLength(1);
    expect(downloadVerified).toHaveBeenCalledOnce();
  });

  it('leaves nothing behind when the archive does not extract', async () => {
    on('linux', 'x64');
    const task = recordingTask(() => Promise.reject(new Error('tar: broken')));

    await expect(ensureLlvmMingw(task)).rejects.toThrow('tar: broken');

    expect(readdirSync(join(cache, 'llvm-mingw'))).toEqual([]);
  });

  it('says where Windows is compiled for', async () => {
    on('darwin', 'arm64');

    await expect(ensureLlvmMingw(recordingTask())).rejects.toThrow('x86-64 Linux');
  });
});
