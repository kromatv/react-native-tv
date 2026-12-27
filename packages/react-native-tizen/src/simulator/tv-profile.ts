import { UsageError } from '../cli/command.ts';

/** The TV to simulate, as the environment the launcher and the shims read. */
export type TvEnvironment = Readonly<Record<string, string>>;

interface TvProfile {
  readonly tizen: string;
  /** The codecs it has no decoder for, by FFmpeg's names. */
  readonly refusedCodecs: readonly string[];
}

const NO_SAMSUNG_TV = ['dts', 'truehd', 'mlp', 'flac'];
const BEFORE_AV1 = [...NO_SAMSUNG_TV, 'av1'];

/**
 * The UHD sets of each model year, with the Tizen version they came with
 * (docs/reference/tizen-media-playback.md, section 2).
 */
const TV_YEARS: Readonly<Record<string, TvProfile>> = {
  2018: { tizen: '4.0', refusedCodecs: BEFORE_AV1 },
  2019: { tizen: '5.0', refusedCodecs: BEFORE_AV1 },
  2020: { tizen: '5.5', refusedCodecs: NO_SAMSUNG_TV },
  2021: { tizen: '6.0', refusedCodecs: NO_SAMSUNG_TV },
  2022: { tizen: '6.5', refusedCodecs: NO_SAMSUNG_TV },
  2023: { tizen: '7.0', refusedCodecs: NO_SAMSUNG_TV },
  2024: { tizen: '8.0', refusedCodecs: NO_SAMSUNG_TV },
  2025: { tizen: '9.0', refusedCodecs: NO_SAMSUNG_TV },
  2026: { tizen: '10.0', refusedCodecs: NO_SAMSUNG_TV },
};

/** The model years `--tv` takes. */
export const TV_MODEL_YEARS = Object.keys(TV_YEARS);

const DEFAULT_YEAR = '2025';

/**
 * How many times slower than the computer in docs/benchmarks.md a 2024 set runs
 * the app's main loop and its JavaScript, and its frame rate, measured there.
 */
const TV_SPEED = {
  RN_TIZEN_SIMULATOR_SLOWNESS: '7 9.5',
  RN_TIZEN_SIMULATOR_FRAME_RATE: '50',
};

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
    RN_TIZEN_SIMULATOR_PLATFORM_VERSION: profile.tizen,
    RN_TIZEN_SIMULATOR_REFUSED_CODECS: profile.refusedCodecs.join(','),
    ...(year === undefined ? {} : TV_SPEED),
  };
}
