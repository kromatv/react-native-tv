import { mkdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { fakeApp } from '../app/app.fixtures.ts';
import type { WindowsAppDirInputs } from './app-dir.ts';
import { resolveWindowsConfig, type WindowsProject } from './windows-project.ts';
import { WINDOWS_PLUGIN } from './windows-settings.ts';

/** A {@link WindowsProject} at `root`, configured by `windows`. */
export function fakeWindowsApp(
  root: string,
  windows: Record<string, unknown> = {},
): WindowsProject {
  const { entryFile, packages } = fakeApp(root);
  const expo = {
    name: 'Demo TV',
    version: '1.2.3',
    plugins: [[WINDOWS_PLUGIN.name, { package: 'org.example.demo', ...windows }]],
  };
  return {
    root,
    config: resolveWindowsConfig(root, expo),
    entryFile,
    packages,
    windowsDir: join(root, 'windows'),
  };
}

/** What the directory of a {@link fakeWindowsApp} is staged from, each file written in `root`. */
export function fakeInputs(root: string): WindowsAppDirInputs {
  const app = fakeWindowsApp(root);
  const file = (name: string, contents = name) => {
    writeFileSync(join(root, name), contents);
    return join(root, name);
  };
  const assetsDir = join(root, 'bundle-assets');
  const licenses = join(root, 'licenses');
  mkdirSync(assetsDir, { recursive: true });
  mkdirSync(join(licenses, 'mpv'), { recursive: true });
  file('libEGL.dll');
  file('libGLESv2.dll');
  return {
    app,
    runtime: file('react-native-webos.exe'),
    mpv: { library: file('built-libmpv-2.dll', 'player'), licenses },
    bundle: { javascript: file('index.js'), bytecode: file('index.windows.hbc'), assetsDir },
    log: null,
    icuData: file('icudt78l.dat'),
    caBundle: file('cacert-2026-12-03.pem', 'certificates'),
  };
}
