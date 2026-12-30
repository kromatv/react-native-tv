import { mkdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { fakeApp } from '../app/app.fixtures.ts';
import { elfHeader } from '../package/ipk.fixtures.ts';
import type { LinuxAppDirInputs } from './app-dir.ts';
import { resolveLinuxConfig, type LinuxProject } from './linux-project.ts';
import { LINUX_PLUGIN } from './linux-settings.ts';

const X86_64 = 62;

/** A {@link LinuxProject} at `root`, configured by `linux`. */
export function fakeLinuxApp(root: string, linux: Record<string, unknown> = {}): LinuxProject {
  const { entryFile, packages } = fakeApp(root);
  const expo = {
    name: 'Demo TV',
    version: '1.2.3',
    plugins: [[LINUX_PLUGIN.name, { package: 'org.example.demo', ...linux }]],
  };
  return {
    root,
    config: resolveLinuxConfig(root, expo),
    entryFile,
    packages,
    linuxDir: join(root, 'linux'),
  };
}

/** What the app directory of a {@link fakeLinuxApp} is staged from, each file written in `root`. */
export function fakeInputs(
  root: string,
  linux: Record<string, unknown> = {},
  runtime: string | Uint8Array = elfHeader(X86_64),
): LinuxAppDirInputs {
  const file = (name: string, contents: string | Uint8Array = name) => {
    writeFileSync(join(root, name), contents);
    return join(root, name);
  };
  const assetsDir = join(root, 'bundle-assets');
  const licenses = join(root, 'licenses');
  mkdirSync(assetsDir, { recursive: true });
  mkdirSync(join(licenses, 'mpv'), { recursive: true });
  return {
    app: fakeLinuxApp(root, linux),
    runtime: file('built-runtime', runtime),
    mpv: { library: file('built-libmpv.so.2', 'player'), licenses },
    bundle: { javascript: file('index.js'), bytecode: file('index.linux.hbc'), assetsDir },
    log: null,
    icuData: file('icudt78l.dat'),
    caBundle: file('cacert-2026-12-03.pem', 'certificates'),
  };
}
