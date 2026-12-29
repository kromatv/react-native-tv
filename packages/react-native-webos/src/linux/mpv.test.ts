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
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { recordingTask } from '../fakes.fixtures.ts';
import { downloadVerified } from '../runtime/download.ts';
import { ensureLibmpv } from './mpv.ts';

vi.mock('../runtime/download.ts', () => ({ downloadVerified: vi.fn() }));

let cache: string;

const buildTask = () =>
  recordingTask((command) => {
    const prefix = command.at(-1) ?? '';
    mkdirSync(join(prefix, 'lib'), { recursive: true });
    mkdirSync(join(prefix, 'licenses', 'ffmpeg'), { recursive: true });
    writeFileSync(join(prefix, 'lib', 'libmpv.so.2'), 'player');
    return '';
  });

beforeEach(() => {
  cache = mkdtempSync(join(tmpdir(), 'rn-linux-mpv-'));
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

    const built = await ensureLibmpv(task);
    const again = await ensureLibmpv(task);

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

  it('leaves no library behind a build that failed', async () => {
    const failing = recordingTask(() => Promise.reject(new Error('ninja failed')));

    await expect(ensureLibmpv(failing)).rejects.toThrow('ninja failed');

    await expect(ensureLibmpv(buildTask())).resolves.toMatchObject({
      library: expect.stringContaining('libmpv.so.2'),
    });
  });
});
