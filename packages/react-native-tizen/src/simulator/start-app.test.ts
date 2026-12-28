import { readFileSync, rmSync } from 'node:fs';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { simulatorInstance } from './instance.ts';
import { instanceFiles } from './paths.ts';
import { runningPid } from './running-app.ts';
import { fakeSimulator, type FakeSimulator } from './simulator.fixtures.ts';
import { startApp, stopApp } from './start-app.ts';
import { tvEnvironment } from './tv-profile.ts';

let simulator: FakeSimulator;

function printed(): string {
  return readFileSync(instanceFiles('ts').log, 'utf8');
}

beforeEach(() => {
  simulator = fakeSimulator();
});

afterEach(async () => {
  await simulator.remove();
  vi.unstubAllEnvs();
});

describe('startApp', () => {
  it('returns the process id of the app once it is up, with its files', async () => {
    const { app, appData, control } = instanceFiles('ts');

    const pid = await startApp(simulator.instance);

    expect(pid).toBe(runningPid(simulator.instance));
    expect(printed()).toContain(`launched with ${app} ${control}`);
    expect(printed()).toContain(`RN_TIZEN_SIMULATOR_DATA_DIR=${appData}`);
  });

  it('starts the app as the TV asked for, in the place of the app that ran', async () => {
    const first = await startApp(simulator.instance);

    const second = await startApp(simulator.instance, tvEnvironment('2019'));

    expect(second).not.toBe(first);
    expect(printed()).toContain('RN_TIZEN_SIMULATOR_PLATFORM_VERSION=5.0');
    expect(printed()).toContain('RN_TIZEN_SIMULATOR_FRAME_RATE=50');
  });

  it('shows what an app that exits as it starts printed', async () => {
    vi.stubEnv('FAIL_AS_IT_STARTS', 'yes');

    await expect(startApp(simulator.instance)).rejects.toThrow('launched with');
    expect(runningPid(simulator.instance)).toBeNull();
  });

  it('asks for a run where no app was staged, or its runtime is gone', async () => {
    const hint = { hint: expect.stringContaining('simulator run --instance') };

    await expect(startApp(simulatorInstance('empty'))).rejects.toMatchObject(hint);
    rmSync(`${simulator.home}/build`, { recursive: true });
    await expect(startApp(simulator.instance)).rejects.toMatchObject(hint);
  });
});

describe('stopApp', () => {
  it('stops the app, and does nothing where none runs', async () => {
    await startApp(simulator.instance);

    await stopApp(simulator.instance);
    await stopApp(simulator.instance);

    expect(runningPid(simulator.instance)).toBeNull();
  });
});
