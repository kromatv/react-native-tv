import { afterEach, describe, expect, it, vi } from 'vitest';
import { findProgram } from '../doctor/find-program.ts';
import { requireMacosBuild } from './requirements.ts';

vi.mock('../doctor/find-program.ts', () => ({ findProgram: vi.fn() }));

const without = (missing: string) =>
  vi.mocked(findProgram).mockImplementation((name) => (name === missing ? null : `/bin/${name}`));

function on(platform: NodeJS.Platform, arch: NodeJS.Architecture): void {
  vi.stubGlobal('process', { ...process, platform, arch });
}

afterEach(() => {
  vi.unstubAllGlobals();
});

describe('requireMacosBuild', () => {
  it('names the program this Mac lacks, and how to get it', () => {
    on('darwin', 'arm64');

    without('meson');
    expect(() => requireMacosBuild()).toThrow('meson');
    without('clang');
    expect(() => requireMacosBuild()).toThrow(
      expect.objectContaining({ hint: 'xcode-select --install' }),
    );
    without('');
    expect(() => requireMacosBuild()).not.toThrow();
  });

  it.each([
    ['linux', 'arm64'],
    ['darwin', 'x64'],
  ] as const)('refuses to build on %s %s', (platform, arch) => {
    on(platform, arch);

    expect(() => requireMacosBuild()).toThrow('Apple silicon');
  });
});
