import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, expect, it, vi } from 'vitest';
import { recordingTask } from '../fakes.fixtures.ts';
import type { InstallerInputs } from './installer.ts';
import { writePackageFile } from './package-file.ts';
import { fakeWindowsApp } from './windows-app.fixtures.ts';

vi.mock('../simulator/llvm-mingw.ts', () => ({ ensureLlvmMingw: async () => '/llvm-mingw' }));

const UPGRADE_CODE = '6F0B1C52-3A7E-4D0C-9B1F-2D5E8A7C4410';
let root: string;

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-windows-msi-'));
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
});

function inputs(settings: Record<string, unknown> = {}): InstallerInputs {
  const appDir = join(root, 'app');
  mkdirSync(join(appDir, 'res'), { recursive: true });
  writeFileSync(join(appDir, 'Demo-TV.exe'), 'program');
  writeFileSync(join(appDir, 'res', 'a & b.txt'), 'text');
  const app = fakeWindowsApp(root, { msi: { upgradeCode: UPGRADE_CODE }, ...settings });
  return { app, appDir, resources: { icon: '/icon.ico', script: '/app.rc' } };
}

const source = () => readFileSync(join(root, 'windows', 'build', 'msi', 'package.wxs'), 'utf8');

it('packs every file of the app, with the shortcuts of its program', async () => {
  const task = recordingTask();

  await writePackageFile(task, inputs(), '/release/Demo.msi');

  expect(task.commands).toEqual([
    ['wixl', '--arch', 'x64', '--output', '/release/Demo.msi', expect.stringMatching(/\.wxs$/)],
  ]);
  expect(source()).toContain(
    `Version="1.2.3" Manufacturer="Demo TV" UpgradeCode="${UPGRADE_CODE}"`,
  );
  expect(source()).toMatch(
    /Id="(\w+)" Name="Demo-TV\.exe" .*"ProgramMenuFolder".*Target="\[#\1\]".*"DesktopFolder".*Target="\[#\1\]"/,
  );
  expect(source()).toMatch(/<Directory Id="Directory1" Name="res">\n.*Name="a &amp; b\.txt"/);
  expect(source().match(/<ComponentRef /g)).toHaveLength(2);
  expect(source()).not.toContain('ShowAppWindow');
});

it('shows the window of an app that has its own installer', async () => {
  const task = recordingTask();

  await writePackageFile(task, inputs({ installer: { component: 'installer' } }), '/Demo.msi');

  expect(task.commands[0]).toContain('/llvm-mingw/bin/x86_64-w64-mingw32-clang++');
  expect(source()).toContain(String.raw`<Property Id="APPPROGRAM" Value="Demo TV\Demo-TV.exe"/>`);
  expect(source()).toContain('NOT Installed AND UILevel = 5');
});
