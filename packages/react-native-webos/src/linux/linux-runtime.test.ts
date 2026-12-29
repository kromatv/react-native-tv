import { mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { Reporter } from '../cli/reporter.ts';
import { capturedOutput } from '../fakes.fixtures.ts';
import { runtimeInputSteps } from '../pipeline/runtime-steps.ts';
import { runtimeBuildDirs } from '../runtime/build-runtime.ts';
import { buildCMakeProject } from '../runtime/cmake.ts';
import { fakeLinuxApp } from './linux-app.fixtures.ts';
import { linuxRuntimeSteps } from './linux-runtime.ts';

vi.mock('../runtime/cmake.ts', async (original) => ({
  ...(await original<typeof import('../runtime/cmake.ts')>()),
  buildCMakeProject: vi.fn(),
}));
vi.mock('../pipeline/runtime-steps.ts', () => ({ runtimeInputSteps: vi.fn() }));

let root: string;

const reporter = () =>
  new Reporter({ verbose: false, out: capturedOutput(), env: { NO_COLOR: '1' } });

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-linux-runtime-'));
  vi.stubEnv('RN_WEBOS_CACHE_DIR', join(root, 'cache'));
  vi.mocked(runtimeInputSteps).mockResolvedValue({
    hermes: { version: '0.1', importFile: '/hermes/Import.cmake', hermesc: '/hermes/hermesc' },
    nativeLibrariesFile: '/libraries.json',
  });
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
  vi.clearAllMocks();
  vi.unstubAllEnvs();
});

describe('linuxRuntimeSteps', () => {
  it('builds the runtime of a Linux computer, without the dev server tooling', async () => {
    const app = fakeLinuxApp(root);
    const { executable } = runtimeBuildDirs(app.packages.reactNative, 'linux');
    vi.mocked(buildCMakeProject).mockImplementation(async () => {
      mkdirSync(dirname(executable), { recursive: true });
      writeFileSync(executable, 'runtime');
    });

    await expect(linuxRuntimeSteps(reporter(), app)).resolves.toBe(executable);

    expect(buildCMakeProject).toHaveBeenCalledWith(
      expect.anything(),
      expect.objectContaining({
        definitions: expect.objectContaining({
          RN_WEBOS_LINUX: 'ON',
          RN_WEBOS_DEVELOPMENT: 'OFF',
          CMAKE_BUILD_TYPE: 'Release',
        }),
      }),
    );
  });

  it('says so when the build made no executable', async () => {
    vi.mocked(buildCMakeProject).mockResolvedValue(undefined);

    await expect(linuxRuntimeSteps(reporter(), fakeLinuxApp(root))).rejects.toThrow(
      'The runtime build produced no',
    );
  });
});
