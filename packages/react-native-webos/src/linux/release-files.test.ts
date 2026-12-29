import { createHash } from 'node:crypto';
import { mkdtempSync, readFileSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { basename, join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it } from 'vitest';
import { fakeLinuxApp } from './linux-app.fixtures.ts';
import { writeReleaseFiles } from './release-files.ts';

const UPDATES = 'https://example.com/tv/latest.json';
let dir: string;

beforeEach(() => {
  dir = mkdtempSync(join(tmpdir(), 'rn-linux-release-'));
});

afterEach(() => {
  rmSync(dir, { recursive: true, force: true });
});

async function released(): Promise<string[]> {
  const appImage = join(dir, 'Demo-TV-1.2.3-x86_64.AppImage');
  writeFileSync(appImage, 'the app');
  const { config } = fakeLinuxApp(dir);
  return writeReleaseFiles({ ...config, updates: UPDATES }, appImage, dir);
}

describe('writeReleaseFiles', () => {
  it('writes the feed under the name its address ends with', async () => {
    const [feed = ''] = await released();

    expect(basename(feed)).toBe('latest.json');
    expect(JSON.parse(readFileSync(feed, 'utf8'))).toEqual({
      version: '1.2.3',
      url: 'https://example.com/tv/Demo-TV-1.2.3-x86_64.AppImage',
      sha256: createHash('sha256').update('the app').digest('hex'),
      size: 7,
    });
  });

  it('writes an installer that knows its feed', async () => {
    const [, script = ''] = await released();

    const text = readFileSync(script, 'utf8');
    expect(basename(script)).toBe('install-Demo-TV.sh');
    expect(text).toContain(`feed_url='${UPDATES}'`);
    expect(text).not.toMatch(/@[A-Z]+@/);
    expect(statSync(script).mode & 0o111).toBe(0o111);
  });
});
