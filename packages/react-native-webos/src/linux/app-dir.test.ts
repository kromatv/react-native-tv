import {
  existsSync,
  mkdtempSync,
  readdirSync,
  readFileSync,
  rmSync,
  statSync,
  writeFileSync,
} from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { plainPng } from '../package/png.fixtures.ts';
import { decodePng, pngSize } from '../package/png-image.ts';
import { stageLinuxApp } from './app-dir.ts';
import { fakeInputs } from './linux-app.fixtures.ts';

vi.mock('../package/app-config-file.ts', () => ({ writeAppConfig: vi.fn(async () => {}) }));
vi.mock('../package/strip-executable.ts', () => ({ stripExecutable: vi.fn() }));

let root: string;
let dir: string;

const read = (...path: string[]) => readFileSync(join(dir, ...path), 'utf8');

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-linux-dir-'));
  dir = join(root, 'AppDir');
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
});

describe('stageLinuxApp', () => {
  it('lays out the directory an AppImage holds', async () => {
    await stageLinuxApp(fakeInputs(root), dir);

    expect(readdirSync(dir).sort()).toEqual([
      '.DirIcon',
      'AppRun',
      'org.example.demo.desktop',
      'org.example.demo.png',
      'usr',
    ]);
    expect(readdirSync(join(dir, 'usr', 'bin'))).toEqual(['react-native-webos']);
    expect(read('usr', 'lib', 'libmpv.so.2')).toBe('player');
    expect(existsSync(join(dir, 'usr', 'share', 'app', 'index.linux.hbc'))).toBe(true);
    expect(readdirSync(join(dir, 'usr', 'share', 'licenses'))).toEqual(['mpv']);
    expect(statSync(join(dir, 'AppRun')).mode & 0o111).toBe(0o111);
  });

  it('replaces what an earlier build left', async () => {
    await stageLinuxApp(fakeInputs(root), dir);
    writeFileSync(join(dir, 'old'), 'old');

    await stageLinuxApp(fakeInputs(root), dir);

    expect(existsSync(join(dir, 'old'))).toBe(false);
  });

  it("gives the scripts the app's name, file and feed", async () => {
    const feed = 'https://example.com/tv/latest.json';

    await stageLinuxApp(fakeInputs(root, { updates: feed }), dir);

    expect(read('usr', 'share', 'setup', 'app.env')).toBe(
      [
        "export APP_ID='org.example.demo'",
        "export APP_NAME='Demo TV'",
        "export APP_FILE='Demo-TV.AppImage'",
        `export APP_UPDATES='${feed}'`,
        "export APP_INSTALLER=''",
        '',
      ].join('\n'),
    );
  });

  it('leaves the place of the app open in the menu entry it installs', async () => {
    await stageLinuxApp(fakeInputs(root), dir);

    expect(read('usr', 'share', 'setup', 'menu.desktop')).toContain('\nExec=@EXEC@\n');
    expect(read('org.example.demo.desktop')).toContain('\nExec=AppRun\n');
    expect(read('org.example.demo.desktop')).not.toContain('@');
  });

  it("scales the app's icon, or draws a plain one", async () => {
    writeFileSync(join(root, 'icon.png'), plainPng(8, 8, [200, 0, 0, 255]));

    await stageLinuxApp(fakeInputs(root, { icon: 'icon.png' }), dir);
    const own = decodePng(readFileSync(join(dir, 'org.example.demo.png')));
    await stageLinuxApp(fakeInputs(root), dir);
    const plain = decodePng(readFileSync(join(dir, 'org.example.demo.png')));

    expect([own.width, own.height, own.pixels[0]]).toEqual([512, 512, 200]);
    expect([plain.width, plain.height, plain.pixels[0]]).toEqual([512, 512, 38]);
  });

  it('keeps the Steam pictures the app names, and only those', async () => {
    writeFileSync(join(root, 'wide.png'), plainPng(12, 4));

    await stageLinuxApp(fakeInputs(root, { steam: { hero: 'wide.png' } }), dir);

    const steam = join(dir, 'usr', 'share', 'setup', 'steam');
    expect(readdirSync(steam)).toEqual(['hero.png']);
    expect(pngSize(readFileSync(join(steam, 'hero.png')))).toEqual({ width: 12, height: 4 });
  });

  it('names a Steam picture that is not there', async () => {
    const inputs = fakeInputs(root, { steam: { logo: 'none.png' } });

    await expect(stageLinuxApp(inputs, dir)).rejects.toThrow('Steam logo picture');
  });
});
