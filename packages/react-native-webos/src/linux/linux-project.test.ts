import { join } from 'node:path';
import { describe, expect, it } from 'vitest';
import { PACKAGE_ROOT } from '../package-paths.ts';
import { loadLinuxProject, resolveLinuxConfig } from './linux-project.ts';
import { LINUX_PLUGIN } from './linux-settings.ts';
import withReactNativeLinux from './plugin.ts';

const settings = (linux: unknown, name = LINUX_PLUGIN.name) => ({
  name: 'Demo',
  plugins: ['expo-font', [name, linux]],
});

describe('loadLinuxProject', () => {
  it('reads an Expo app and where its Linux app is built', () => {
    const root = join(PACKAGE_ROOT, 'example');

    const app = loadLinuxProject(root);

    expect(app).toMatchObject({ root, linuxDir: join(root, 'linux') });
    expect(app.config.packageId).not.toBe('');
  });
});

describe('resolveLinuxConfig', () => {
  it("fills what the settings leave out from the app's own fields", () => {
    const expo = { ...settings({ package: 'org.example.demo' }), version: '2.0.0', icon: 'a.png' };

    expect(resolveLinuxConfig('/app', expo)).toMatchObject({
      packageId: 'org.example.demo',
      title: 'Demo',
      version: '2.0.0',
      icon: 'a.png',
      feed: undefined,
      steam: {},
    });
  });

  it('takes the settings before the fields of the app', () => {
    const linux = {
      package: 'org.example.demo',
      title: 'Demo on Linux',
      version: '3.1.0',
      icon: 'linux.png',
      locales: ['fr', 'en', 'fr'],
      updates: 'https://example.com/tv/latest.json',
      steam: { hero: 'hero.png' },
    };

    expect(resolveLinuxConfig('/app', settings(linux))).toEqual({
      packageId: 'org.example.demo',
      title: 'Demo on Linux',
      version: '3.1.0',
      icon: 'linux.png',
      locales: ['fr', 'en'],
      feed: 'https://example.com/tv/latest.json',
      steam: { hero: 'hero.png' },
      window: undefined,
    });
  });

  it('gives the app a window on a desktop when it asks for one', () => {
    const linux = { package: 'org.example.demo', window: { width: 1600 } };

    expect(resolveLinuxConfig('/app', settings(linux)).window).toEqual({
      title: 'Demo',
      width: 1600,
      height: 800,
      minWidth: 960,
      minHeight: 600,
    });
  });

  it('finds the plugin by the path of its file too', () => {
    const root = join(PACKAGE_ROOT, 'example');
    const expo = settings({ package: 'org.example.demo' }, '../dist/linux/plugin.js');

    expect(resolveLinuxConfig(root, expo).packageId).toBe('org.example.demo');
  });

  it('says how to add the settings to an app that has none', () => {
    expect(() => resolveLinuxConfig('/app', { name: 'Demo' })).toThrow(LINUX_PLUGIN.name);
  });

  it('names a field of the app it cannot use', () => {
    expect(() => resolveLinuxConfig('/app', { name: "It's" })).toThrow('expo.name: ');
  });

  it.each([
    ['a title that a shell would read', { title: "Demo'; reboot" }, 'title'],
    ['an address that is not https', { updates: 'http://example.com/latest.json' }, 'updates'],
    ['an address with a shell character', { updates: 'https://example.com/$(id)' }, 'updates'],
    ['a picture that is not a PNG', { steam: { hero: 'hero.jpg' } }, 'steam.hero'],
    ['a field it does not know', { colour: 'red' }, 'colour'],
  ])('refuses %s', (_, linux, field) => {
    const expo = settings({ package: 'org.example.demo', ...linux });

    expect(() => resolveLinuxConfig('/app', expo)).toThrow(field);
  });
});

describe('withReactNativeLinux', () => {
  it('returns the config unchanged for settings it accepts', () => {
    const config = { name: 'Demo' };

    expect(withReactNativeLinux(config, { package: 'org.example.demo' })).toBe(config);
    expect(withReactNativeLinux(config)).toBe(config);
  });

  it('fails with every problem in the settings', () => {
    const props = { package: 'Not an id', title: '' };

    expect(() => withReactNativeLinux({}, props)).toThrow(/\.package: .*\n.*\.title: /);
  });
});
