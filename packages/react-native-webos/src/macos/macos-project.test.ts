import { join } from 'node:path';
import { describe, expect, it } from 'vitest';
import { PACKAGE_ROOT } from '../package-paths.ts';
import { loadMacosProject, resolveMacosConfig } from './macos-project.ts';
import { MACOS_PLUGIN } from './macos-settings.ts';
import withReactNativeMacos from './plugin.ts';

const UPDATES = {
  feed: 'https://example.com/tv/latest.json',
  publicKey: 'RWRLVL34s6tnGz4IOevd5CSXjNGS2C04nnT6HU5nlUPWC9H2SXdIYqvC',
};

const settings = (macos: unknown) => ({
  name: 'Demo',
  version: '1.2.3',
  plugins: [[MACOS_PLUGIN.name, macos]],
});

describe('loadMacosProject', () => {
  it('reads an Expo app and where its Mac app is built', () => {
    const root = join(PACKAGE_ROOT, 'example');

    const app = loadMacosProject(root);

    expect(app).toMatchObject({ root, macosDir: join(root, 'macos') });
    expect(app.config.packageId).not.toBe('');
  });
});

describe('resolveMacosConfig', () => {
  it('opens a window named after the app, and adds nothing the app did not ask for', () => {
    const config = resolveMacosConfig('/app', settings({ package: 'org.example.demo' }));

    expect(config.window).toMatchObject({ title: 'Demo', width: 1280, height: 800 });
    expect(config.infoPlist).toEqual({});
    expect(config.updates).toBeUndefined();
  });

  it('names the version an update must be newer than', () => {
    const macos = { package: 'org.example.demo', updates: UPDATES };

    expect(resolveMacosConfig('/app', settings(macos)).updates).toEqual({
      ...UPDATES,
      version: '1.2.3',
    });
  });

  it('refuses what a property list cannot hold', () => {
    const macos = { package: 'org.example.demo', infoPlist: { NSNothing: null } };

    expect(() => resolveMacosConfig('/app', settings(macos))).toThrow('infoPlist');
  });
});

describe('withReactNativeMacos', () => {
  it('returns the config unchanged for settings it accepts and names those it does not', () => {
    const config = { name: 'Demo' };

    expect(withReactNativeMacos(config, { package: 'org.example.demo' })).toBe(config);
    expect(() => withReactNativeMacos(config, { replaces: 'Old Demo' })).toThrow('replaces');
  });
});
