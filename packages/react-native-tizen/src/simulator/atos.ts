import { basename } from 'node:path';
import { runSync } from '../exec.ts';
import type { FrameResolver } from '../logs/native-crash.ts';

const TIMEOUT_MS = 20_000;

function describe(line: string): string | null {
  const name = line.replace(/ \(in [^)]*\)/, '').trim();
  return name === '' || name.startsWith('0x') ? null : name;
}

/** Resolves the frames in `library`, a Mac's, with the `atos` of Xcode's command line tools. */
export function atosFrameResolver(library: string): FrameResolver {
  const name = basename(library);
  return (frames) => {
    const own = frames.filter((frame) => frame.library === name);
    if (own.length === 0) return frames.map(() => null);
    const addresses = own.map((frame) => `0x${frame.offset}`);
    const names = atos(library, addresses);
    let next = 0;
    return frames.map((frame) => (frame.library === name ? (names[next++] ?? null) : null));
  };
}

function atos(library: string, addresses: readonly string[]): (string | null)[] {
  try {
    return runSync(['atos', '-o', library, ...addresses], { timeoutMs: TIMEOUT_MS })
      .trimEnd()
      .split('\n')
      .map(describe);
  } catch {
    return [];
  }
}
