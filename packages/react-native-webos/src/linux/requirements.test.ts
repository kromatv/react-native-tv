import { afterEach, describe, expect, it, vi } from 'vitest';
import { recordingTask } from '../fakes.fixtures.ts';
import { requireLinuxBuild } from './requirements.ts';

vi.mock('../doctor/find-program.ts', () => ({ findProgram: () => '/bin/dpkg-query' }));

function on(platform: NodeJS.Platform, arch: NodeJS.Architecture): void {
  vi.stubGlobal('process', { ...process, platform, arch });
}

const dpkg = (...missing: readonly string[]) =>
  recordingTask(([, , , , ...names]) =>
    names
      .map((name) => `${name} ${missing.includes(name) ? 'not-installed' : 'installed'}`)
      .join('\n'),
  );

afterEach(() => {
  vi.unstubAllGlobals();
});

describe('requireLinuxBuild', () => {
  it('names the packages the video player is built with that this computer lacks', async () => {
    on('linux', 'x64');

    await expect(requireLinuxBuild(dpkg('meson', 'libvulkan-dev'))).rejects.toMatchObject({
      hint: 'sudo apt-get install -y --no-install-recommends meson libvulkan-dev',
    });
    await expect(requireLinuxBuild(dpkg())).resolves.toBeUndefined();
  });

  it.each([
    ['darwin', 'x64'],
    ['linux', 'arm64'],
  ] as const)('refuses to build on %s %s', async (platform, arch) => {
    on(platform, arch);

    await expect(requireLinuxBuild(dpkg())).rejects.toThrow('x86-64');
  });
});
