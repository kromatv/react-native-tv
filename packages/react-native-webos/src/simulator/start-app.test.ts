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
  it('returns the process id of the app once it is up', async () => {
    const pid = await startApp(simulator.instance);

    expect(pid).toBe(runningPid(simulator.instance));
    expect(printed()).toContain('RN_WEBOS_SIMULATOR_SCREEN=1920x1080');
    expect(printed()).toContain('RN_WEBOS_UHD=true');
  });

  it('starts the app with launch parameters, on the screen and the TV asked for', async () => {
    const tv = tvEnvironment('2019');

    await startApp(simulator.instance, { launchParams: '{"a":1}', screen: '1280x720', tv });

    expect(printed()).toContain('launched with {"a":1}');
    expect(printed()).toContain('RN_WEBOS_SIMULATOR_SCREEN=1280x720');
    expect(printed()).toContain('RN_WEBOS_UHD=false');
    expect(printed()).toContain('RN_WEBOS_PLATFORM_VERSION=4.5.0');
  });

  it("keeps the screen of the instance's last start, in the place of the app that ran", async () => {
    const first = await startApp(simulator.instance, { screen: '1280x720' });

    const second = await startApp(simulator.instance);

    expect(second).not.toBe(first);
    expect(printed()).toContain('RN_WEBOS_SIMULATOR_SCREEN=1280x720');
  });

  it('shows what an app that exits as it starts printed', async () => {
    const start = startApp(simulator.instance, { launchParams: '{"fail":true}' });

    await expect(start).rejects.toThrow('launched with {"fail":true}');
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
