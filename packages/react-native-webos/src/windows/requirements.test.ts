import { afterEach, describe, expect, it, vi } from 'vitest';
import { recordingTask } from '../fakes.fixtures.ts';
import { requireWindowsBuild } from './requirements.ts';

vi.mock('../doctor/find-program.ts', () => ({ findProgram: () => '/bin/dpkg-query' }));

const NO_PACKAGE = { msi: undefined };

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

    await expect(requireWindowsBuild(dpkg('nsis'), NO_PACKAGE)).rejects.toMatchObject({
      hint: 'sudo apt-get install -y --no-install-recommends nsis',
    });
    await expect(requireWindowsBuild(dpkg(''), NO_PACKAGE)).resolves.toBeUndefined();
  });

  it('asks for what writes a package only of an app that has one', async () => {
    on('linux', 'x64');
    const msi = { upgradeCode: '6F0B1C52-3A7E-4D0C-9B1F-2D5E8A7C4410' };

    await expect(requireWindowsBuild(dpkg('wixl'), NO_PACKAGE)).resolves.toBeUndefined();
    await expect(requireWindowsBuild(dpkg('wixl'), { msi })).rejects.toMatchObject({
      hint: 'sudo apt-get install -y --no-install-recommends wixl',
    });
  });

  it('refuses to build on Windows itself', async () => {
    on('win32', 'x64');

    await expect(requireWindowsBuild(dpkg(''), NO_PACKAGE)).rejects.toThrow('built on Linux');
  });
});
