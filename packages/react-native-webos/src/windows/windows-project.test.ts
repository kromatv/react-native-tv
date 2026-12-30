import { join } from 'node:path';
import { describe, expect, it } from 'vitest';
import { PACKAGE_ROOT } from '../package-paths.ts';
import withReactNativeWindows from './plugin.ts';
import { loadWindowsProject, resolveWindowsConfig } from './windows-project.ts';
import { WINDOWS_PLUGIN } from './windows-settings.ts';

const UPDATES = {
  feed: 'https://example.com/tv/latest.json',
  publicKey: 'RWRLVL34s6tnGz4IOevd5CSXjNGS2C04nnT6HU5nlUPWC9H2SXdIYqvC',
};

const settings = (windows: unknown) => ({
  name: 'Demo',
  plugins: [[WINDOWS_PLUGIN.name, windows]],
});

describe('loadWindowsProject', () => {
  it('reads an Expo app and where its Windows app is built', () => {
    const root = join(PACKAGE_ROOT, 'example');

    const app = loadWindowsProject(root);

    expect(app).toMatchObject({ root, windowsDir: join(root, 'windows') });
    expect(app.config.packageId).not.toBe('');
  });
});

describe('resolveWindowsConfig', () => {
  it('opens a window of a common size, named after the app', () => {
    const { window } = resolveWindowsConfig('/app', settings({ package: 'org.example.demo' }));

    expect(window).toEqual({
      title: 'Demo',
      width: 1280,
      height: 800,
      minWidth: 960,
      minHeight: 600,
    });
  });

  it('takes the size the app asks for', () => {
    const windows = { package: 'org.example.demo', title: 'Big', window: { width: 1600 } };

    expect(resolveWindowsConfig('/app', settings(windows)).window).toMatchObject({
      title: 'Big',
      width: 1600,
      height: 800,
    });
  });

  it('names the version an update must be newer than', () => {
    const windows = { package: 'org.example.demo', version: '1.2.3-beta.4', updates: UPDATES };

    expect(resolveWindowsConfig('/app', settings(windows)).updates).toEqual({
      ...UPDATES,
      version: '1.2.3-beta.4',
    });
    expect(
      resolveWindowsConfig('/app', settings({ package: 'org.example.demo' })).updates,
    ).toBeUndefined();
  });

  it.each([
    ['a version no update can be compared with', { version: '1.2' }, '1.2.3-beta.4, not 1.2'],
    [
      'a feed that is not https',
      { updates: { ...UPDATES, feed: 'http://example.com/a.json' } },
      'updates.feed',
    ],
    [
      'a key minisign did not write',
      { updates: { ...UPDATES, publicKey: 'untrusted' } },
      'updates.publicKey',
    ],
  ])('refuses updates with %s', (_mistake, change, message) => {
    const windows = { package: 'org.example.demo', updates: UPDATES, ...change };

    expect(() => resolveWindowsConfig('/app', settings(windows))).toThrow(message);
  });

  it('names the installed app it takes the place of, never itself', () => {
    const windows = { package: 'org.example.demo', replaces: 'Old Demo' };

    expect(resolveWindowsConfig('/app', settings(windows)).replaces).toBe('Old Demo');
    expect(() =>
      resolveWindowsConfig('/app', settings({ ...windows, replaces: 'org.example.demo' })),
    ).toThrow('cannot take its own place');
    expect(() =>
      resolveWindowsConfig('/app', settings({ ...windows, replaces: 'Old\\Demo' })),
    ).toThrow('replaces');
  });

  it('draws its own installer in a small window, and has a package, where it asks for them', () => {
    const msi = { upgradeCode: '6F0B1C52-3A7E-4D0C-9B1F-2D5E8A7C4410' };

    const asked = settings({ package: 'org.example.demo', installer: { component: 'setup' }, msi });
    const config = resolveWindowsConfig(PACKAGE_ROOT, asked);
    const plain = resolveWindowsConfig(PACKAGE_ROOT, settings({ package: 'org.example.demo' }));

    expect(config.installer).toEqual({ appKey: 'setup', width: 880, height: 560 });
    expect(config.msi).toEqual(msi);
    expect(plain).toMatchObject({ installer: undefined, msi: undefined });
  });

  it('refuses a window nothing fits in', () => {
    const windows = { package: 'org.example.demo', window: { minWidth: 10 } };

    expect(() => resolveWindowsConfig('/app', settings(windows))).toThrow('window.minWidth');
  });
});

describe('withReactNativeWindows', () => {
  it('returns the config unchanged for settings it accepts and names those it does not', () => {
    const config = { name: 'Demo' };

    expect(withReactNativeWindows(config, { package: 'org.example.demo' })).toBe(config);
    expect(withReactNativeWindows(config)).toBe(config);
    expect(() => withReactNativeWindows(config, { steam: {} })).toThrow('steam');
  });
});
