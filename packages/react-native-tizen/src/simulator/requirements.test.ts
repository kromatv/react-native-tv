import { afterEach, describe, expect, it, vi } from 'vitest';
import { findProgram } from '../doctor/find-program.ts';
import { recordingTask } from '../fakes.fixtures.ts';
import { requireSupportedSystem, requireToBuild, requireToRun } from './requirements.ts';

vi.mock('../doctor/find-program.ts', () => ({
  findProgram: vi.fn((name: string) => `/bin/${name}`),
}));

function on(platform: NodeJS.Platform): void {
  vi.stubGlobal('process', { ...process, platform });
}

function dpkg(...missing: readonly string[]) {
  return recordingTask(([, , , , ...names]) =>
    names
      .map((name) => `${name} ${missing.includes(name) ? 'not-installed' : 'installed'}`)
      .join('\n'),
  );
}

afterEach(() => {
  vi.unstubAllGlobals();
  vi.mocked(findProgram).mockImplementation((name) => `/bin/${name}`);
});

describe('requireSupportedSystem', () => {
  it('takes macOS, Linux and Windows', () => {
    expect(() => requireSupportedSystem('darwin')).not.toThrow();
    expect(() => requireSupportedSystem('linux')).not.toThrow();
    expect(() => requireSupportedSystem('win32')).not.toThrow();
    expect(() => requireSupportedSystem('freebsd')).toThrow(
      'The simulator runs on macOS, Linux and Windows',
    );
  });
});

describe('requireToRun', () => {
  it('names the packages a Debian system lacks', async () => {
    on('linux');

    await expect(requireToRun(dpkg('libmpv2', 'libatomic1'))).rejects.toMatchObject({
      hint: 'sudo apt-get install -y --no-install-recommends libatomic1 libmpv2',
    });
    await expect(requireToRun(dpkg())).resolves.toBeUndefined();
  });

  it('asks nothing of another Linux, nor of a Mac', async () => {
    const task = dpkg('libmpv2');
    on('darwin');
    await requireToRun(task);
    on('linux');
    vi.mocked(findProgram).mockReturnValue(null);
    await requireToRun(task);

    expect(task.commands).toEqual([]);
  });
});

describe('requireToBuild', () => {
  it('sends Windows to a computer that compiles', async () => {
    on('win32');

    await expect(requireToBuild(dpkg())).rejects.toMatchObject({
      hint: expect.stringContaining('simulator pack --for windows-x64'),
    });
  });

  it('names the compiler or tool that is not here', async () => {
    on('darwin');
    vi.mocked(findProgram).mockImplementation((name) => (name === 'ninja' ? null : `/bin/${name}`));

    await expect(requireToBuild(dpkg())).rejects.toThrow(
      'The simulator is compiled with ninja, which is not here',
    );
  });

  it('names the packages a Debian system compiles with', async () => {
    on('linux');

    await expect(requireToBuild(dpkg('libx11-dev'))).rejects.toMatchObject({
      hint: expect.stringMatching(/ libx11-dev$/),
    });
    await expect(requireToBuild(dpkg())).resolves.toBeUndefined();
  });

  it('asks for no library of this computer to compile for Windows', async () => {
    on('linux');
    const windows = { platform: 'win32', arch: 'x64' } as const;

    await expect(requireToBuild(dpkg('libx11-dev'), windows)).resolves.toBeUndefined();
    await expect(requireToBuild(dpkg('clang'), windows)).rejects.toMatchObject({
      hint: expect.stringMatching(/ clang$/),
    });
  });
});
