import { describe, expect, it } from 'vitest';
import { tvEnvironment } from './tv-profile.ts';

describe('tvEnvironment', () => {
  it("is a recent TV at this computer's speed when no year is given", () => {
    expect(tvEnvironment(undefined)).toEqual({
      RN_WEBOS_SIMULATOR_PLATFORM_VERSION: '10.0.0',
      RN_WEBOS_SIMULATOR_REFUSED_CODECS: 'truehd,mlp,flac',
    });
  });

  it("is the year's TV at a TV's speed", () => {
    expect(tvEnvironment('2019')).toEqual({
      RN_WEBOS_SIMULATOR_PLATFORM_VERSION: '4.5.0',
      RN_WEBOS_SIMULATOR_REFUSED_CODECS: 'truehd,mlp,flac,opus,av1',
      RN_WEBOS_SIMULATOR_SLOWNESS: '7 9.5',
    });
  });

  it('refuses a year it knows no TV of', () => {
    expect(() => tvEnvironment('2016')).toThrow(
      '--tv takes a model year from 2018 to 2026, got 2016',
    );
  });
});
