import {
  existsSync,
  mkdirSync,
  mkdtempSync,
  readdirSync,
  readFileSync,
  rmSync,
  writeFileSync,
} from 'node:fs';
import { tmpdir } from 'node:os';
import { basename, dirname, join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { recordingTask } from '../fakes.fixtures.ts';
import { downloadVerified } from '../runtime/download.ts';
import { ensureLibmpv } from './mpv.ts';

vi.mock('../runtime/download.ts', () => ({ downloadVerified: vi.fn() }));
vi.mock('../simulator/llvm-mingw.ts', () => ({
  ensureLlvmMingw: vi.fn(async () => '/llvm-mingw'),
}));

let cache: string;

const buildTask = (library = join('lib', 'libmpv.so.2')) =>
  recordingTask((command) => {
    const prefix = command.at(-1) ?? '';
    mkdirSync(dirname(join(prefix, library)), { recursive: true });
    mkdirSync(join(prefix, 'licenses', 'ffmpeg'), { recursive: true });
    writeFileSync(join(prefix, library), 'player');
    return '';
  });

beforeEach(() => {
  cache = mkdtempSync(join(tmpdir(), 'rn-computer-mpv-'));
  vi.stubEnv('RN_WEBOS_CACHE_DIR', cache);
});

afterEach(() => {
  rmSync(cache, { recursive: true, force: true });
  vi.clearAllMocks();
  vi.unstubAllEnvs();
});

describe('ensureLibmpv', () => {
  it('downloads every pinned source, builds once and keeps the library and its licences', async () => {
    const task = buildTask();

    const built = await ensureLibmpv(task, 'linux');
    const again = await ensureLibmpv(task, 'linux');

    expect(again).toEqual(built);
    expect(readFileSync(built.library, 'utf8')).toBe('player');
    expect(readdirSync(built.licenses)).toEqual(['ffmpeg']);
    expect(existsSync(join(built.library, '..', 'build'))).toBe(false);
    expect(task.commands).toHaveLength(1);
    expect(vi.mocked(downloadVerified).mock.calls.map(([url]) => url)).toEqual(
      expect.arrayContaining([
        expect.stringContaining('ffmpeg'),
        expect.stringContaining('mbedtls'),
      ]),
    );
  });

  it('builds a library of its own for Windows, with the compiler and headers for it', async () => {
    const task = buildTask(join('bin', 'libmpv-2.dll'));

    const windows = await ensureLibmpv(task, 'windows');
    const linux = await ensureLibmpv(buildTask(), 'linux');

    expect(basename(windows.library)).toBe('libmpv-2.dll');
    expect(dirname(windows.library)).not.toBe(dirname(linux.library));
    expect(task.commands[0]).toContain('windows');
    expect(vi.mocked(downloadVerified).mock.calls.map(([url]) => url)).toEqual(
      expect.arrayContaining([expect.stringContaining('zlib'), expect.stringContaining('SDL')]),
    );
  });

  it('takes the headers of ANGLE for a Mac, and what macOS itself has from there', async () => {
    const mac = await ensureLibmpv(buildTask(join('lib', 'libmpv.2.dylib')), 'macos');

    const sources = vi.mocked(downloadVerified).mock.calls.map(([url]) => url);
    expect(basename(mac.library)).toBe('libmpv.2.dylib');
    expect(sources).toContainEqual(expect.stringContaining('SDL'));
    expect(sources).not.toContainEqual(expect.stringContaining('zlib'));
  });

  it('leaves no library behind a build that failed', async () => {
    const failing = recordingTask(() => Promise.reject(new Error('ninja failed')));

    await expect(ensureLibmpv(failing, 'linux')).rejects.toThrow('ninja failed');

    await expect(ensureLibmpv(buildTask(), 'linux')).resolves.toMatchObject({
      library: expect.stringContaining('libmpv.so.2'),
    });
  });
});
