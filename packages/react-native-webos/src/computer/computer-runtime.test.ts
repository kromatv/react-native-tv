import { mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { Reporter } from '../cli/reporter.ts';
import { capturedOutput } from '../fakes.fixtures.ts';
import { runtimeInputSteps } from '../pipeline/runtime-steps.ts';
import { runtimeBuildDirs } from '../runtime/build-runtime.ts';
import { buildCMakeProject } from '../runtime/cmake.ts';
import { fakeLinuxApp } from '../linux/linux-app.fixtures.ts';
import { computerRuntimeSteps } from './computer-runtime.ts';

vi.mock('../runtime/cmake.ts', async (original) => ({
  ...(await original<typeof import('../runtime/cmake.ts')>()),
  buildCMakeProject: vi.fn(),
}));
vi.mock('../pipeline/runtime-steps.ts', () => ({ runtimeInputSteps: vi.fn() }));
vi.mock('../simulator/llvm-mingw.ts', () => ({
  ensureLlvmMingw: vi.fn(async () => '/llvm-mingw'),
}));

let root: string;

const reporter = () =>
  new Reporter({ verbose: false, out: capturedOutput(), env: { NO_COLOR: '1' } });

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-computer-runtime-'));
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

describe('computerRuntimeSteps', () => {
  it('builds the runtime of a Linux computer, without the dev server tooling', async () => {
    const app = fakeLinuxApp(root);
    const { executable } = runtimeBuildDirs(app.packages.reactNative, 'linux');
    vi.mocked(buildCMakeProject).mockImplementation(async () => {
      mkdirSync(dirname(executable), { recursive: true });
      writeFileSync(executable, 'runtime');
    });

    await expect(computerRuntimeSteps(reporter(), app, { target: 'linux' })).resolves.toBe(
      executable,
    );

    expect(buildCMakeProject).toHaveBeenCalledWith(
      expect.anything(),
      expect.objectContaining({
        definitions: expect.objectContaining({
          RN_WEBOS_COMPUTER: 'ON',
          RN_WEBOS_DEVELOPMENT: 'OFF',
          CMAKE_BUILD_TYPE: 'Release',
        }),
      }),
    );
  });

  it('cross-compiles an executable for Windows, with what the app adds to it', async () => {
    const app = fakeLinuxApp(root);
    const { executable } = runtimeBuildDirs(app.packages.reactNative, 'windows');
    vi.mocked(buildCMakeProject).mockImplementation(async () => {
      mkdirSync(dirname(executable), { recursive: true });
      writeFileSync(executable, 'runtime');
    });
    const definitions = { RN_WEBOS_APP_RESOURCES: '/app.rc' };

    const built = await computerRuntimeSteps(reporter(), app, { target: 'windows', definitions });

    expect(built).toMatch(/react-native-webos\.exe$/);
    expect(vi.mocked(buildCMakeProject).mock.lastCall?.[1].definitions).toMatchObject({
      RN_WEBOS_COMPUTER: 'ON',
      LLVM_MINGW_DIR: '/llvm-mingw',
      RN_WEBOS_APP_RESOURCES: '/app.rc',
    });
  });

  it('says so when the build made no executable', async () => {
    vi.mocked(buildCMakeProject).mockResolvedValue(undefined);

    await expect(
      computerRuntimeSteps(reporter(), fakeLinuxApp(root), { target: 'linux' }),
    ).rejects.toThrow('The runtime build produced no');
  });
});
