import { mkdtempSync, readFileSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it } from 'vitest';
import { decodePng } from '../package/png-image.ts';
import { versionNumbers, writeExecutableResources } from './executable-resources.ts';
import { fakeWindowsApp } from './windows-app.fixtures.ts';

let root: string;

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-windows-resources-'));
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
});

describe('versionNumbers', () => {
  it.each([
    ['1.2.3', '1,2,3,0'],
    ['0.1.41-3679044', '0,1,41,0'],
    ['2', '2,0,0,0'],
    ['1.99999.x', '1,65535,0,0'],
  ])('writes %s as %s', (version, numbers) => {
    expect(versionNumbers(version)).toBe(numbers);
  });
});

describe('writeExecutableResources', () => {
  it('names the app and its version, letters outside ASCII escaped', async () => {
    const app = fakeWindowsApp(root, { title: 'Démo' });

    const { script, icon } = await writeExecutableResources(app, join(root, 'resources'));

    const text = readFileSync(script, 'utf8');
    expect(text).toContain(`1 ICON "${icon}"`);
    expect(text).toContain('L"D\\x00e9mo"');
    expect(text).toContain('FILEVERSION 1,2,3,0');
    expect(text).not.toMatch(/@[A-Z]+@/);
  });

  it('writes an icon that holds a picture of each size Windows shows', async () => {
    const { icon } = await writeExecutableResources(fakeWindowsApp(root), root);

    const file = readFileSync(icon);
    const pictures = Array.from({ length: file.readUInt16LE(4) }, (_, index) => {
      const entry = 6 + 16 * index;
      const start = file.readUInt32LE(entry + 12);
      const { width } = decodePng(file.subarray(start, start + file.readUInt32LE(entry + 8)));
      return { named: file.readUInt8(entry) || 256, width };
    });
    expect(pictures.map(({ width }) => width)).toEqual([16, 20, 24, 32, 40, 48, 64, 128, 256]);
    expect(pictures.every(({ named, width }) => named === width)).toBe(true);
  });
});
