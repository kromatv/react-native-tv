import { UsageError } from '../cli/command.ts';

/** The TV to simulate, as the environment run.sh and the runtime read. */
export type TvEnvironment = Readonly<Record<string, string>>;

interface TvProfile {
  /** The webOS TV platform version its sets came with. */
  readonly webos: string;
  /** The codecs it has no decoder for, by FFmpeg's names. */
  readonly refusedCodecs: readonly string[];
}

const NO_LG_TV = ['truehd', 'mlp', 'flac'];
const BEFORE_OPUS = [...NO_LG_TV, 'opus'];
const BEFORE_AV1 = [...BEFORE_OPUS, 'av1'];

/**
 * The sets of each model year, with the platform version they came with
 * (docs/reference/webos-tv-platform.md, section 1) and what they do not decode
 * (docs/reference/webos-media-playback.md, section 3).
 */
const TV_YEARS: Readonly<Record<string, TvProfile>> = {
  2018: { webos: '4.0.0', refusedCodecs: BEFORE_AV1 },
  2019: { webos: '4.5.0', refusedCodecs: BEFORE_AV1 },
  2020: { webos: '5.0.0', refusedCodecs: BEFORE_OPUS },
  2021: { webos: '6.0.0', refusedCodecs: BEFORE_OPUS },
  2022: { webos: '7.0.0', refusedCodecs: BEFORE_OPUS },
  2023: { webos: '8.0.0', refusedCodecs: BEFORE_OPUS },
  2024: { webos: '9.0.0', refusedCodecs: NO_LG_TV },
  2025: { webos: '10.0.0', refusedCodecs: NO_LG_TV },
  2026: { webos: '11.0.0', refusedCodecs: NO_LG_TV },
};

/** The model years `--tv` takes. */
export const TV_MODEL_YEARS = Object.keys(TV_YEARS);

const DEFAULT_YEAR = '2025';

/**
 * How many times slower than the computer in docs/benchmarks.md a TV runs the
 * app's main loop and its JavaScript.
 */
const TV_SLOWNESS = '7 9.5';

/**
 * What the simulated TV is told to be: the set of the model year `year` at a
 * TV's speed, or a recent one at this computer's speed when no year is given.
 */
export function tvEnvironment(year: string | undefined): TvEnvironment {
  const profile = TV_YEARS[year ?? DEFAULT_YEAR];
  if (profile === undefined) {
    throw new UsageError(
      `--tv takes a model year from ${TV_MODEL_YEARS.at(0)} to ${TV_MODEL_YEARS.at(-1)}, got ${year}`,
      'simulator',
    );
  }
  return {
    RN_WEBOS_SIMULATOR_PLATFORM_VERSION: profile.webos,
    RN_WEBOS_SIMULATOR_REFUSED_CODECS: profile.refusedCodecs.join(','),
    ...(year === undefined ? {} : { RN_WEBOS_SIMULATOR_SLOWNESS: TV_SLOWNESS }),
  };
}
