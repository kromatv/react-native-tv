import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { fakeApp } from '../app/app.fixtures.ts';
import { loadAppProject } from '../app/app-project.ts';
import { Reporter } from '../cli/reporter.ts';
import { capturedOutput, recordingTask, type CapturedOutput } from '../fakes.fixtures.ts';
import { listenForLogs, type LogServer } from '../logs/log-server.ts';
import { devServerBundleStep } from '../package/dev-server-bundle.ts';
import { bundleStep, appSetupSteps } from '../pipeline/package-steps.ts';
import { simulatorInstance } from '../simulator/instance.ts';
import { instanceFiles } from '../simulator/paths.ts';
import {
  compileSimulatorRuntime,
  packSimulatorRuntime,
  readySimulatorRuntime,
  unpackSimulatorRuntime,
} from '../simulator/prebuilt-runtime.ts';
import { requireToRun } from '../simulator/requirements.ts';
import { stageApp } from '../simulator/stage-app.ts';
import { startApp } from '../simulator/start-app.ts';
import { thisSystem } from '../simulator/system.ts';
import { showWindow } from '../simulator/window.ts';
import {
  buildForSimulator,
  packForSimulator,
  prepareSimulator,
  runInSimulator,
} from './simulator-run.ts';

const ROOT = '/work/app';

vi.mock('../app/app-project.ts', () => ({ loadAppProject: vi.fn() }));
vi.mock('../logs/log-server.ts', () => ({ listenForLogs: vi.fn() }));
vi.mock('../pipeline/package-steps.ts', () => ({
  bundleStep: vi.fn(),
  appSetupSteps: vi.fn(),
}));
vi.mock('../package/dev-server-bundle.ts', () => ({ devServerBundleStep: vi.fn() }));
vi.mock('../runtime/icu-data.ts', () => ({
  ensureIcuData: vi.fn(async () => '/cache/icudt77l.dat'),
}));
vi.mock('../simulator/requirements.ts', () => ({ requireToRun: vi.fn() }));
vi.mock('../simulator/start-app.ts', () => ({
  startApp: vi.fn(async () => 4242),
  stopApp: vi.fn(),
}));
vi.mock('../simulator/window.ts', () => ({ showWindow: vi.fn() }));
vi.mock('../runtime/ca-bundle.ts', () => ({
  ensureCaBundle: vi.fn(async () => '/cache/roots.pem'),
}));
vi.mock('../simulator/prebuilt-runtime.ts', () => ({
  compileSimulatorRuntime: vi.fn(),
  packSimulatorRuntime: vi.fn(),
  readySimulatorRuntime: vi.fn(),
  unpackSimulatorRuntime: vi.fn(),
}));
vi.mock('../simulator/stage-app.ts', () => ({ stageApp: vi.fn() }));
vi.mock('../cli/log-level-option.ts', async (importOriginal) => ({
  ...(await importOriginal<typeof import('../cli/log-level-option.ts')>()),
  untilInterrupted: vi.fn(async () => undefined),
}));

const instance = simulatorInstance('ts');
const context = { cwd: ROOT };
let out: CapturedOutput;
let reporter: Reporter;
let server: LogServer;

beforeEach(() => {
  out = capturedOutput();
  reporter = new Reporter({ verbose: false, out, env: { NO_COLOR: '1' } });
  vi.mocked(loadAppProject).mockReturnValue(fakeApp(ROOT));
  vi.mocked(readySimulatorRuntime).mockResolvedValue({ key: '0123456789ab', origin: 'built' });
  vi.mocked(bundleStep).mockResolvedValue({
    javascript: '/b/index.webos.js',
    bytecode: '/b/index.webos.hbc',
    assetsDir: '/b/assets',
  });
  server = { port: instance.logPort, capture: vi.fn(), close: vi.fn(async () => undefined) };
  vi.mocked(listenForLogs).mockResolvedValue(server);
});

afterEach(() => {
  vi.clearAllMocks();
});

describe('prepareSimulator', () => {
  it('checks what the runtime needs and builds the runtime for the app', async () => {
    const prepared = await prepareSimulator(reporter, {}, context);
    await prepareSimulator(reporter, { bundle: 'app.hbc' }, context);

    expect(appSetupSteps).toHaveBeenCalledOnce();
    expect(prepared.runtime).toBe('0123456789ab');
    expect(requireToRun).toHaveBeenCalled();
    expect(out.text()).toMatch(/(Linux|macOS), 0123456789ab/);
  });

  it('notes when it waits for another build of the same runtime', async () => {
    vi.mocked(readySimulatorRuntime).mockImplementationOnce(async (_task, _app, onWait) => {
      onWait();
      return { key: '', origin: 'built' };
    });

    await prepareSimulator(reporter, {}, context);

    expect(out.text()).toContain('Another simulator build is running');
  });
});

describe('buildForSimulator', () => {
  it('compiles the runtime even where one is published', async () => {
    vi.mocked(compileSimulatorRuntime).mockResolvedValue({ key: 'ba9876543210', origin: 'built' });

    await buildForSimulator(reporter, {}, context);

    expect(readySimulatorRuntime).not.toHaveBeenCalled();
    expect(out.text()).toMatch(/(Linux|macOS), ba9876543210/);
  });
});

describe('packForSimulator', () => {
  it('writes the archive to --out, or says it is published already', async () => {
    vi.mocked(packSimulatorRuntime).mockResolvedValueOnce('/work/app/dist/runtime.tar.gz');
    vi.mocked(packSimulatorRuntime).mockResolvedValueOnce(null);

    await packForSimulator(reporter, { out: 'dist' }, context);
    await packForSimulator(reporter, { for: 'windows-x64' }, context);

    const asked = vi.mocked(packSimulatorRuntime).mock.calls.map(([, , where]) => where);
    expect(asked).toEqual([
      { dir: join(ROOT, 'dist'), system: thisSystem() },
      { dir: ROOT, system: { platform: 'win32', arch: 'x64' } },
    ]);
    expect(out.text()).toContain('/work/app/dist/runtime.tar.gz');
    expect(out.text()).toContain('published already');
  });
});

describe('runInSimulator', () => {
  it("bundles, stages and starts the app with its logs streaming to the instance's port", async () => {
    await runInSimulator(reporter, {}, context, instance);

    expect(listenForLogs).toHaveBeenCalledWith(instance.logPort, expect.anything(), {
      inUseHint: expect.stringContaining('--instance ts'),
    });
    expect(bundleStep).toHaveBeenCalledWith(
      reporter,
      expect.anything(),
      instanceFiles('ts').bundle,
    );
    expect(stageApp).toHaveBeenCalledWith(
      instance,
      expect.anything(),
      expect.objectContaining({ bytecode: '/b/index.webos.hbc' }),
      { host: '127.0.0.1', port: instance.logPort },
      { key: '0123456789ab', icuData: '/cache/icudt77l.dat', caBundle: '/cache/roots.pem' },
    );
    expect(startApp).toHaveBeenCalled();
    expect(server.close).toHaveBeenCalled();
  });

  it('starts the bytecode --bundle names and its assets without bundling, and prints no logs with --no-logs', async () => {
    await runInSimulator(
      reporter,
      { bundle: import.meta.filename, 'no-logs': true },
      context,
      instance,
    );

    expect(bundleStep).not.toHaveBeenCalled();
    expect(listenForLogs).not.toHaveBeenCalled();
    expect(stageApp).toHaveBeenCalledWith(
      instance,
      expect.anything(),
      { bytecode: import.meta.filename, assetsDir: join(import.meta.dirname, 'assets') },
      { host: '127.0.0.1', port: instance.logPort },
      expect.anything(),
    );
  });

  it('runs on the runtime in the archive --runtime names', async () => {
    const task = expect.anything();
    vi.mocked(unpackSimulatorRuntime).mockResolvedValue({
      key: 'ba9876543210',
      origin: 'unpacked',
    });

    await runInSimulator(
      reporter,
      { runtime: 'dist/runtime.tar.gz', 'no-logs': true },
      context,
      instance,
    );

    expect(readySimulatorRuntime).not.toHaveBeenCalled();
    expect(unpackSimulatorRuntime).toHaveBeenCalledWith(task, task, `${ROOT}/dist/runtime.tar.gz`);
    expect(out.text()).toContain('ba9876543210, from its archive');
  });

  it('refuses a --bundle that does not exist', async () => {
    await expect(
      runInSimulator(reporter, { bundle: 'missing.hbc', 'no-logs': true }, context, instance),
    ).rejects.toThrow(`The bytecode ${ROOT}/missing.hbc does not exist`);
    expect(stageApp).not.toHaveBeenCalled();
  });

  it('loads the bundle from the dev server with --dev-server', async () => {
    const devBundle = {
      javascript: '/b/index.webos.js',
      bytecode: '/b/index.webos.hbc',
      assetsDir: '/b/assets',
      bundleUrl: 'http://127.0.0.1:8081/.expo/.virtual-metro-entry.bundle?platform=webos',
    };
    vi.mocked(devServerBundleStep).mockResolvedValue(devBundle);

    await runInSimulator(
      reporter,
      { 'dev-server': 'http://localhost:8081', 'no-logs': true },
      context,
      instance,
    );

    expect(bundleStep).not.toHaveBeenCalled();
    expect(devServerBundleStep).toHaveBeenCalledWith(
      reporter,
      expect.anything(),
      instanceFiles('ts').bundle,
      'http://localhost:8081',
      expect.any(Function),
    );
    expect(await vi.mocked(devServerBundleStep).mock.calls[0]?.[4](recordingTask())).toBe(
      '127.0.0.1',
    );
    expect(vi.mocked(stageApp).mock.calls[0]?.[2]).toBe(devBundle);
  });

  it('shows the screen in a window with --gui', async () => {
    await runInSimulator(reporter, { gui: true, 'no-logs': true }, context, instance);

    expect(showWindow).toHaveBeenCalledWith(instance);
  });

  it('closes the log server when the start fails', async () => {
    vi.mocked(startApp).mockRejectedValueOnce(new Error('no window'));

    await expect(runInSimulator(reporter, {}, context, instance)).rejects.toThrow('no window');
    expect(server.close).toHaveBeenCalled();
  });
});
