import { existsSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { fakeApp } from '../app/app.fixtures.ts';
import { recordingTask } from '../fakes.fixtures.ts';
import { buildCMakeProject } from '../runtime/cmake.ts';
import { withLock } from './build-lock.ts';
import { runtimeDir } from './paths.ts';
import { runtimeKeys, runtimeLock } from './runtimes.ts';
import { FAKE_RUNTIME, fakeSimulator, type FakeSimulator } from './simulator.fixtures.ts';
import {
  appRuntimeKey,
  buildSimulatorRuntime,
  cleanSimulatorRuntimes,
} from './simulator-runtime.ts';

vi.mock('../runtime/build-runtime.ts', () => ({
  ensureCodegen: vi.fn(async () => false),
  RUNTIME_EXECUTABLE: 'react-native-webos',
}));
vi.mock('../runtime/cmake.ts', async (importOriginal) => ({
  ...(await importOriginal<typeof import('../runtime/cmake.ts')>()),
  buildCMakeProject: vi.fn(),
}));
vi.mock('../runtime/hermes-host.ts', () => ({
  ensureHermesHostCompilers: vi.fn(async () => ({ importFile: '/hermes.cmake' })),
}));
vi.mock('../libraries/prepare-native-libraries.ts', () => ({
  prepareNativeLibraries: vi.fn(async () => ({
    file: '/libraries.json',
    libraries: [],
    warnings: [],
  })),
}));

const UNUSED = 'aaaaaaaaaaaa';

let simulator: FakeSimulator;

function demoApp() {
  writeFileSync(join(simulator.home, 'package.json'), '{"name":"app"}');
  return fakeApp(simulator.home);
}

beforeEach(() => {
  simulator = fakeSimulator();
  vi.stubEnv('RN_WEBOS_CACHE_DIR', join(simulator.home, 'cache'));
  vi.mocked(buildCMakeProject).mockImplementation(async (_task, { build }) => {
    simulator.build(build.slice(-FAKE_RUNTIME.length));
  });
});

afterEach(async () => {
  await simulator.remove();
  vi.clearAllMocks();
  vi.unstubAllEnvs();
});

describe('buildSimulatorRuntime', () => {
  it("compiles the runtime under the app's key, with its native libraries", async () => {
    const task = recordingTask();
    const app = demoApp();

    const key = await buildSimulatorRuntime(task, app, vi.fn());

    expect(key).toBe(appRuntimeKey(app));
    expect(task.progressed).toEqual(['codegen', 'compiling']);
    expect(buildCMakeProject).toHaveBeenCalledWith(
      task,
      expect.objectContaining({
        build: runtimeDir(key),
        definitions: expect.objectContaining({
          RN_WEBOS_HERMES_HOST_COMPILERS: '/hermes.cmake',
          RN_WEBOS_LIBRARIES_FILE: '/libraries.json',
        }),
        targets: ['react-native-webos'],
      }),
    );
    expect(existsSync(runtimeLock(key))).toBe(false);
  });

  it('waits for the build of the same runtime another command runs', async () => {
    const app = demoApp();
    let finish = () => undefined;
    const other = withLock(
      runtimeLock(appRuntimeKey(app)),
      vi.fn(),
      () =>
        new Promise<void>((done) => {
          finish = () => void done();
        }),
    );

    await buildSimulatorRuntime(recordingTask(), app, () => finish());
    await other;

    expect(buildCMakeProject).toHaveBeenCalledOnce();
  });
});

describe('cleanSimulatorRuntimes', () => {
  it('removes the builds no instance runs', () => {
    simulator.build(UNUSED);

    expect(cleanSimulatorRuntimes()).toEqual([UNUSED]);
    expect(runtimeKeys()).toEqual([FAKE_RUNTIME]);
  });
});
