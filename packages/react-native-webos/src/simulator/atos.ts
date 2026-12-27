import { basename } from 'node:path';
import { runSync } from '../exec.ts';
import type { FrameResolver } from '../logs/native-crash.ts';

const TIMEOUT_MS = 20_000;
const LOAD_ADDRESS = 0x1_0000_0000n;

function describe(line: string): string | null {
  const name = line.replace(/ \(in [^)]*\)/, '').trim();
  return name === '' || name.startsWith('0x') ? null : name;
}

function addressOf(offset: string): string {
  const address = BigInt(`0x${offset}`) + LOAD_ADDRESS;
  return `0x${address.toString(16)}`;
}

/** Resolves the frames in `executable`, a Mac's, with the `atos` of Xcode's command line tools. */
export function atosFrameResolver(executable: string): FrameResolver {
  const name = basename(executable);
  return (frames) => {
    const own = frames.filter((frame) => frame.library === name);
    if (own.length === 0) return frames.map(() => null);
    const addresses = own.map((frame) => addressOf(frame.offset));
    const names = atos(executable, addresses);
    let next = 0;
    return frames.map((frame) => (frame.library === name ? (names[next++] ?? null) : null));
  };
}

function atos(executable: string, addresses: readonly string[]): (string | null)[] {
  try {
    return runSync(['atos', '-o', executable, ...addresses], { timeoutMs: TIMEOUT_MS })
      .trimEnd()
      .split('\n')
      .map(describe);
  } catch {
    return [];
  }
}
