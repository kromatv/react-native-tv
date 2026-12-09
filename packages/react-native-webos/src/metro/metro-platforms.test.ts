import { rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { afterEach, describe, expect, it } from 'vitest';
import { appDir } from '../app/app-dir.fixtures.ts';
import { FixableError } from '../errors.ts';
import { metroPlatforms, webosMetroIssue } from './metro-platforms.ts';

const dirs: string[] = [];

afterEach(() => {
  for (const dir of dirs.splice(0)) rmSync(dir, { recursive: true, force: true });
});

function app(metroConfig: string | null): string {
  const dir = appDir({ name: 'Metro', slug: 'metro' });
  dirs.push(dir);
  if (metroConfig !== null) writeFileSync(join(dir, 'metro.config.mjs'), metroConfig);
  return dir;
}

describe('metroPlatforms', { timeout: 30_000 }, () => {
  it("loads an ES module Metro config as expo start does, with Expo's own platforms", () => {
    const dir = app("export default { resolver: { platforms: ['ios', 'android', 'webos'] } };\n");

    expect(metroPlatforms(dir)).toEqual(expect.arrayContaining(['ios', 'android', 'webos']));
    expect(webosMetroIssue(dir)).toBeNull();
  });

  it('names rn-webos init when the config does not know webos, or there is none', () => {
    const issue = webosMetroIssue(app(null));

    expect(issue).toBeInstanceOf(FixableError);
    expect(issue?.message).toContain('does not know the webos platform');
    expect(issue?.hint).toContain('npx rn-webos init');
  });

  it('takes the Metro config a config plugin names for Expo, as expo start does', () => {
    const dir = app(null);
    writeFileSync(
      join(dir, 'tv.metro.cjs'),
      "module.exports = { resolver: { platforms: ['ios', 'android', 'webos'] } };\n",
    );
    writeFileSync(
      join(dir, 'plugin.cjs'),
      "module.exports = (config) => { process.env.EXPO_OVERRIDE_METRO_CONFIG = require('node:path').join(__dirname, 'tv.metro.cjs'); return config; };\n",
    );
    writeFileSync(
      join(dir, 'app.json'),
      JSON.stringify({ expo: { name: 'Metro', slug: 'metro', plugins: ['./plugin.cjs'] } }),
    );

    expect(webosMetroIssue(dir)).toBeNull();
  });

  it('says why when Expo cannot load the config', () => {
    const dir = app("throw new Error('broken metro config');\n");

    expect(() => metroPlatforms(dir)).toThrow(
      "Could not load the app's Metro config: broken metro config",
    );
  });
});
