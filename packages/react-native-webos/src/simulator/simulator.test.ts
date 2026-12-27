import { existsSync, readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { simulatorInstance } from './instance.ts';
import { instanceFiles } from './paths.ts';
import { fakeSimulator, type FakeSimulator } from './simulator.fixtures.ts';
import {
  openUrl,
  pressKeys,
  pushFile,
  saveScreenshot,
  sendControl,
  sendLifecycle,
  sendPointer,
} from './simulator.ts';
import { startApp } from './start-app.ts';
import { showWindow } from './window.ts';

let simulator: FakeSimulator;

async function received(...lines: readonly string[]): Promise<void> {
  await vi.waitFor(() => {
    const printed = readFileSync(instanceFiles('ts').log, 'utf8').trimEnd().split('\n');
    expect(printed.slice(-lines.length)).toEqual(lines);
  });
}

beforeEach(async () => {
  simulator = fakeSimulator();
  await startApp(simulator.instance);
});

afterEach(async () => {
  await simulator.remove();
  vi.unstubAllEnvs();
});

describe('the control channel of an instance', () => {
  it('takes keys, held ones for their time, lifecycle events, deep links and the window', async () => {
    await pressKeys(simulator.instance, ['Down', 'Enter:30']);
    sendLifecycle(simulator.instance, 'pause');
    openUrl(simulator.instance, 'app://x');
    showWindow(simulator.instance);

    await received('key Down', 'key-hold Enter 30', 'pause', 'open-url app://x', 'window shown');
  });

  it("moves the remote's pointer, presses its button and turns its wheel", async () => {
    sendPointer(simulator.instance, [
      { type: 'move', x: 960, y: 540 },
      { type: 'down' },
      { type: 'up' },
      { type: 'wheel', notches: -3 },
    ]);

    await received('pointer-move 960 540', 'pointer-down', 'pointer-up', 'pointer-wheel -3');
  });

  it('refuses a line break and a hold that is no number', async () => {
    expect(() => sendControl(simulator.instance, 'open-url', ['a\nb'])).toThrow(
      'The open-url argument cannot hold a line break',
    );
    await expect(pressKeys(simulator.instance, ['Enter:long'])).rejects.toThrow(
      'Not a hold in milliseconds: Enter:long',
    );
  });

  it('says how to start an app where none runs', () => {
    expect(() => sendLifecycle(simulatorInstance('idle'), 'pause')).toThrow(
      'No app is running in instance idle',
    );
  });
});

describe('saveScreenshot', () => {
  it('saves the picture the app draws and leaves none behind', async () => {
    const path = join(simulator.home, 'shots', 'screen.png');

    expect(await saveScreenshot(simulator.instance, path)).toBe(path);
    expect(readFileSync(path, 'utf8')).toBe('png\n');
    expect(readdirSync(instanceFiles('ts').dir)).not.toContainEqual(expect.stringMatching(/png$/));
  });
});

describe('pushFile', () => {
  it("copies a file into the app's data", () => {
    const source = join(simulator.home, 'session.json');
    writeFileSync(source, '{}');

    pushFile(simulator.instance, source, 'my-app/session.json');

    const copied = join(instanceFiles('ts').appData, 'data', 'my-app', 'session.json');
    expect(readFileSync(copied, 'utf8')).toBe('{}');
  });

  it("refuses a file that is not there and a path out of the app's data", () => {
    const missing = join(simulator.home, 'missing');

    expect(() => pushFile(simulator.instance, missing, 'a')).toThrow('does not exist');
    expect(() => pushFile(simulator.instance, import.meta.filename, 'a/../../b')).toThrow(
      "Not a path in the app's data: a/../../b",
    );
    expect(existsSync(join(instanceFiles('ts').appData, 'b'))).toBe(false);
  });
});
