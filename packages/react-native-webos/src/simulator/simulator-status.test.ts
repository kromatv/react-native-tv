import { mkdirSync, writeFileSync } from 'node:fs';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { simulatorInstance } from './instance.ts';
import { instanceFiles, runtimeDir } from './paths.ts';
import { FAKE_RUNTIME, fakeSimulator, type FakeSimulator } from './simulator.fixtures.ts';
import { describeApp, describeRuntime, readSimulatorStatus } from './simulator-status.ts';
import { startApp } from './start-app.ts';

let simulator: FakeSimulator;

beforeEach(() => {
  simulator = fakeSimulator();
});

afterEach(async () => {
  await simulator.remove();
  vi.unstubAllEnvs();
});

describe('readSimulatorStatus', () => {
  it('knows every runtime build and what runs in every instance', async () => {
    mkdirSync(runtimeDir('aaaaaaaaaaaa'));
    simulator.stage(simulatorInstance('ui'), FAKE_RUNTIME);
    const pid = await startApp(simulator.instance);

    const { runtimes, instances } = readSimulatorStatus();

    expect(runtimes).toContainEqual({ key: FAKE_RUNTIME, built: true });
    expect(runtimes).toContainEqual({ key: 'aaaaaaaaaaaa', built: false });
    expect(instances.map((instance) => describeApp(instance.name, instance)).sort()).toEqual([
      `running (pid ${pid})`,
      'stopped: rn-webos simulator restart --instance ui',
    ]);
  });

  it('points at the crash report of an app that crashed', () => {
    const files = instanceFiles('ts');
    writeFileSync(files.pid, '5120\n');
    writeFileSync(files.log, '{"level":"error","message":"Native crash: SIGSEGV at 0x0"}\n');

    const [crashed] = readSimulatorStatus().instances;

    expect(describeApp('ts', crashed)).toBe(
      'crashed (pid 5120): rn-webos simulator crash --instance ts',
    );
  });

  it('reads a computer that never ran the simulator', async () => {
    await simulator.remove();

    expect(readSimulatorStatus()).toEqual({ runtimes: [], instances: [] });
  });
});

describe('describeApp', () => {
  it('offers a run for an instance that holds no app', () => {
    expect(describeApp('ui', undefined)).toBe('not started: rn-webos simulator run --instance ui');
  });
});

describe('describeRuntime', () => {
  it('says when a build is not finished', () => {
    expect(describeRuntime({ key: FAKE_RUNTIME, built: true })).toBe(FAKE_RUNTIME);
    expect(describeRuntime({ key: FAKE_RUNTIME, built: false })).toBe(`${FAKE_RUNTIME}, not built`);
  });
});
