import { existsSync, mkdtempSync, readdirSync, readFileSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { recordingTask } from '../fakes.fixtures.ts';
import { infoPlist, stageMacosApp } from './app-bundle.ts';
import { writeDiskImage } from './disk-image.ts';
import { fakeInputs, fakeMacosApp } from './macos-app.fixtures.ts';

vi.mock('../package/app-config-file.ts', () => ({ writeAppConfig: vi.fn(async () => {}) }));

let root: string;

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-macos-bundle-'));
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
});

describe('stageMacosApp', () => {
  it('lays out a bundle, the libraries and the resources each in their directory', async () => {
    const inputs = fakeInputs(root);
    const bundle = join(root, 'Demo TV.app');
    const contents = join(bundle, 'Contents');

    await stageMacosApp(recordingTask(), inputs, bundle);

    expect(readdirSync(contents).sort()).toEqual([
      'Frameworks',
      'Info.plist',
      'MacOS',
      'Resources',
    ]);
    expect(readdirSync(join(contents, 'Frameworks')).sort()).toEqual([
      'libEGL.dylib',
      'libGLESv2.dylib',
      'libmpv.2.dylib',
    ]);
    expect(existsSync(join(contents, 'Resources', 'licenses', 'mpv'))).toBe(true);
    const res = join(contents, 'Resources', 'res');
    expect(existsSync(join(res, 'index.macos.hbc'))).toBe(true);
    const config = readFileSync(join(res, 'react-native-webos.json'), 'utf8');
    expect(JSON.parse(config)).toMatchObject({ window: { title: 'Demo TV', width: 1280 } });
  });

  it('signs the libraries before the bundle that holds them', async () => {
    const task = recordingTask();
    const bundle = join(root, 'Demo TV.app');

    await stageMacosApp(task, fakeInputs(root), bundle);

    const frameworks = join(bundle, 'Contents', 'Frameworks');
    const signed = task.commands.filter(([program]) => program === 'codesign');
    expect(signed.map((command) => command.at(-1))).toEqual([
      join(frameworks, 'libEGL.dylib'),
      join(frameworks, 'libGLESv2.dylib'),
      join(frameworks, 'libmpv.2.dylib'),
      bundle,
    ]);
  });
});

describe('infoPlist', () => {
  it('names the app, its executable and a version Apple accepts', () => {
    const plist = infoPlist(fakeMacosApp(root).config);

    expect(plist).toContain('<key>CFBundleIdentifier</key><string>org.example.demo</string>');
    expect(plist).toContain('<key>CFBundleExecutable</key><string>Demo-TV</string>');
    expect(plist).toContain('<key>CFBundleShortVersionString</key><string>1.2.3</string>');
    expect(plist).toContain('<key>CFBundleVersion</key><string>1.2.3-beta.4</string>');
  });

  it('takes what the app adds, before its own', () => {
    const app = fakeMacosApp(root, {
      infoPlist: { NSLocalNetworkUsageDescription: 'To find <your> server', CFBundleName: 'Mine' },
    });

    const plist = infoPlist(app.config);

    expect(plist).toContain('<string>To find &lt;your&gt; server</string>');
    expect(plist).toContain('<key>CFBundleName</key><string>Mine</string>');
  });
});

describe('writeDiskImage', () => {
  it('packs the app beside a link to the Applications folder', async () => {
    const task = recordingTask();
    const workDir = join(root, 'image');

    await writeDiskImage(task, { bundle: '/release/Demo TV.app', workDir }, '/release/Demo.dmg');

    expect(readdirSync(workDir)).toEqual(['Applications']);
    expect(task.commands).toEqual([
      ['ditto', '/release/Demo TV.app', join(workDir, 'Demo TV.app')],
      expect.arrayContaining(['hdiutil', 'Demo TV', workDir, '/release/Demo.dmg']),
    ]);
  });
});
