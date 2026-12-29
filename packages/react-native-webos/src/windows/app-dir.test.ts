import { existsSync, mkdtempSync, readdirSync, readFileSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { recordingTask } from '../fakes.fixtures.ts';
import { stageWindowsApp } from './app-dir.ts';
import { writeInstaller } from './installer.ts';
import { fakeInputs } from './windows-app.fixtures.ts';

vi.mock('../package/app-config-file.ts', () => ({ writeAppConfig: vi.fn(async () => {}) }));

let root: string;

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-windows-dir-'));
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
});

describe('stageWindowsApp', () => {
  it('lays out what the installer installs, the libraries beside the executable', async () => {
    const task = recordingTask();
    const inputs = fakeInputs(root);
    const dir = join(root, 'app');

    await stageWindowsApp(task, inputs, dir);

    expect(readdirSync(dir).sort()).toEqual([
      'libEGL.dll',
      'libGLESv2.dll',
      'libmpv-2.dll',
      'licenses',
      'res',
    ]);
    expect(task.commands).toEqual([
      [
        expect.stringContaining('llvm-strip'),
        '--strip-all',
        '-o',
        join(dir, 'Demo-TV.exe'),
        inputs.runtime,
      ],
    ]);
    const config = readFileSync(join(dir, 'res', 'react-native-webos.json'), 'utf8');
    expect(JSON.parse(config)).toMatchObject({ window: { title: 'Demo TV', width: 1280 } });
    expect(existsSync(join(dir, 'res', 'index.windows.hbc'))).toBe(true);
  });
});

describe('writeInstaller', () => {
  it('gives the installer the names and the files of the app', async () => {
    const task = recordingTask();
    const { app } = fakeInputs(root);
    const resources = { script: '/app.rc', icon: '/app.ico' };

    await writeInstaller(task, { app, appDir: '/app', resources }, '/release/setup.exe');

    expect(task.commands[0]).toEqual(
      expect.arrayContaining([
        'makensis',
        '-DAPP_ID=org.example.demo',
        '-DAPP_NAME=Demo TV',
        '-DAPP_EXECUTABLE=Demo-TV.exe',
        '-DAPP_ICON=/app.ico',
        '-DOUTPUT=/release/setup.exe',
      ]),
    );
  });
});
