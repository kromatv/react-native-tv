import { afterEach, describe, expect, it, vi } from 'vitest';
import { recordingTask } from '../fakes.fixtures.ts';
import { requireWindowsBuild } from './requirements.ts';

vi.mock('../doctor/find-program.ts', () => ({ findProgram: () => '/bin/dpkg-query' }));

const dpkg = (missing: string) =>
  recordingTask(([, , , , ...names]) =>
    names
      .filter((name) => name !== missing)
      .map((name) => `${name} installed`)
      .join('\n'),
  );

function on(platform: NodeJS.Platform, arch: NodeJS.Architecture): void {
  vi.stubGlobal('process', { ...process, platform, arch });
}

afterEach(() => {
  vi.unstubAllGlobals();
});

describe('requireWindowsBuild', () => {
  it('names what makes the installer when this computer lacks it', async () => {
    on('linux', 'x64');

    await expect(requireWindowsBuild(dpkg('nsis'))).rejects.toMatchObject({
      hint: 'sudo apt-get install -y --no-install-recommends nsis',
    });
    await expect(requireWindowsBuild(dpkg(''))).resolves.toBeUndefined();
  });

  it('refuses to build on Windows itself', async () => {
    on('win32', 'x64');

    await expect(requireWindowsBuild(dpkg(''))).rejects.toThrow('built on Linux');
  });
});
