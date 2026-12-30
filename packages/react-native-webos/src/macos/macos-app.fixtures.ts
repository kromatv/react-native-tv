import { mkdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { fakeApp } from '../app/app.fixtures.ts';
import type { MacosAppInputs } from './app-bundle.ts';
import { resolveMacosConfig, type MacosProject } from './macos-project.ts';
import { MACOS_PLUGIN } from './macos-settings.ts';

/** A {@link MacosProject} at `root`, configured by `macos`. */
export function fakeMacosApp(root: string, macos: Record<string, unknown> = {}): MacosProject {
  const { entryFile, packages } = fakeApp(root);
  const expo = {
    name: 'Demo TV',
    version: '1.2.3-beta.4',
    plugins: [[MACOS_PLUGIN.name, { package: 'org.example.demo', ...macos }]],
  };
  return {
    root,
    config: resolveMacosConfig(root, expo),
    entryFile,
    packages,
    macosDir: join(root, 'macos'),
  };
}

/** What the bundle of a {@link fakeMacosApp} is staged from, each file written in `root`. */
export function fakeInputs(root: string): MacosAppInputs {
  const app = fakeMacosApp(root);
  const file = (name: string, contents = name) => {
    writeFileSync(join(root, name), contents);
    return join(root, name);
  };
  const assetsDir = join(root, 'bundle-assets');
  const licenses = join(root, 'licenses');
  mkdirSync(assetsDir, { recursive: true });
  mkdirSync(join(licenses, 'mpv'), { recursive: true });
  file('libEGL.dylib');
  file('libGLESv2.dylib');
  return {
    app,
    runtime: file('react-native-webos'),
    mpv: { library: file('built-libmpv.2.dylib', 'player'), licenses },
    bundle: { javascript: file('index.js'), bytecode: file('index.macos.hbc'), assetsDir },
    log: null,
    icuData: file('icudt78l.dat'),
    caBundle: file('cacert-2026-12-03.pem', 'certificates'),
  };
}
