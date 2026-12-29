import { join } from 'node:path';
import { describe, expect, it } from 'vitest';
import { PACKAGE_ROOT } from '../package-paths.ts';
import { withWebOS, type MetroConfigLike } from '../metro/with-webos.ts';
import { withLinux, withTvPlatform } from './metro.ts';

const app: MetroConfigLike = { projectRoot: join(PACKAGE_ROOT, 'example') };

describe('withLinux', () => {
  it('adds linux to the platforms Metro knows', () => {
    expect(withLinux(app).resolver?.platforms).toEqual(['ios', 'android', 'linux']);
  });

  it('goes with the webOS platform of the same package, under the name an umbrella looks for', () => {
    const config = withTvPlatform(withWebOS(app));

    expect(config.resolver?.platforms).toEqual(['ios', 'android', 'webos', 'linux']);
  });
});
