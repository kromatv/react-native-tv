import { mkdirSync, mkdtempSync, readFileSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { recordingTask } from '../fakes.fixtures.ts';
import { downloadVerified } from '../runtime/download.ts';
import { writeAppImage } from './app-image.ts';

vi.mock('../runtime/download.ts', () => ({ downloadVerified: vi.fn() }));

let root: string;

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-linux-image-'));
  vi.stubEnv('RN_WEBOS_CACHE_DIR', join(root, 'cache'));
  vi.mocked(downloadVerified).mockImplementation(async (_url, _digest, file) => {
    mkdirSync(dirname(file), { recursive: true });
    writeFileSync(file, 'loader,');
  });
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
  vi.unstubAllEnvs();
});

describe('writeAppImage', () => {
  it('writes the loader, then the packed directory, as one program', async () => {
    const target = join(root, 'Demo.AppImage');
    const task = recordingTask(([, , image = '']) => {
      writeFileSync(image, 'image');
      return '';
    });

    await writeAppImage(task, join(root, 'AppDir'), target);

    expect(readFileSync(target, 'utf8')).toBe('loader,image');
    expect(statSync(target).mode & 0o111).toBe(0o111);
    expect(task.commands[0]?.slice(0, 2)).toEqual(['mksquashfs', join(root, 'AppDir')]);
  });

  it('gives every file the same time, so a build repeats byte for byte', async () => {
    const task = recordingTask(([, , image = '']) => {
      writeFileSync(image, 'image');
      return '';
    });

    await writeAppImage(task, root, join(root, 'Demo.AppImage'));

    expect(task.commands[0]?.join(' ')).toContain('-mkfs-time 0 -all-time 0');
  });
});
