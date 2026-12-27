import { mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { recordingTask } from '../fakes.fixtures.ts';
import * as guest from './guest.ts';
import { simulatorInstance } from './instance.ts';
import {
  crashReport,
  openUrl,
  pressKeys,
  printLog,
  pushFile,
  saveScreenshot,
  sendControl,
  sendLifecycle,
  startApp,
  stopSimulator,
} from './simulator.ts';

vi.mock('./guest.ts', async (importOriginal) => ({
  ...(await importOriginal<typeof import('./guest.ts')>()),
  guestRun: vi.fn(async () => ''),
  guestSpawn: vi.fn(async () => undefined),
}));

const instance = simulatorInstance('ts');
let dir: string;

beforeEach(() => {
  dir = mkdtempSync(join(tmpdir(), 'rn-webos-simulator-'));
});

afterEach(() => {
  rmSync(dir, { recursive: true, force: true });
  vi.clearAllMocks();
});

describe('the guest scripts of an instance', () => {
  it("reads the app's process id from the last line run prints", async () => {
    vi.mocked(guest.guestRun).mockResolvedValue('starting\n4242\n');

    expect(await startApp(recordingTask(), instance)).toBe(4242);
    expect(guest.guestRun).toHaveBeenCalledWith(
      expect.anything(),
      ['bash', expect.stringMatching(/guest\/run\.sh$/)],
      expect.objectContaining({ RN_WEBOS_SIMULATOR_INSTANCE: 'ts' }),
    );
  });

  it('starts the app with launch parameters on the screen asked for', async () => {
    vi.mocked(guest.guestRun).mockResolvedValue('4242\n');

    await startApp(recordingTask(), instance, { launchParams: '{"a":1}', screen: '1280x720' });

    expect(guest.guestRun).toHaveBeenLastCalledWith(
      expect.anything(),
      ['bash', expect.stringMatching(/guest\/run\.sh$/), '{"a":1}'],
      expect.objectContaining({ RN_WEBOS_SIMULATOR_SCREEN: '1280x720' }),
    );
  });

  it('refuses a control argument holding a line break', async () => {
    await expect(sendControl(recordingTask(), instance, 'open-url', ['a\nb'])).rejects.toThrow(
      'The open-url argument cannot hold a line break',
    );
    expect(guest.guestRun).not.toHaveBeenCalled();
  });

  it('sends a deep link as an open-url control', async () => {
    await openUrl(recordingTask(), instance, 'app://x');

    expect(guest.guestRun).toHaveBeenCalledWith(
      expect.anything(),
      ['bash', expect.stringMatching(/control\.sh$/), 'open-url', 'app://x'],
      expect.anything(),
    );
  });

  it('prints the log with the lines and follow flag asked for', async () => {
    await printLog(instance, { lines: 20, follow: true });

    expect(guest.guestSpawn).toHaveBeenCalledWith(
      ['bash', expect.stringMatching(/logs\.sh$/), '-n', '20', '-f'],
      expect.anything(),
    );
  });

  it('returns the crash report', async () => {
    vi.mocked(guest.guestRun).mockResolvedValue('#0 abort\n');

    expect(await crashReport(recordingTask(), instance)).toBe('#0 abort\n');
  });

  it('writes a screenshot through a partial file', async () => {
    vi.mocked(guest.guestSpawn).mockImplementation(async (_command, streams) => {
      if (typeof streams?.stdout === 'number') writeFileSync(streams.stdout, 'png');
    });
    const path = join(dir, 'shots', 'screen.png');

    expect(await saveScreenshot(instance, path)).toBe(path);
    expect(readFileSync(path, 'utf8')).toBe('png');
  });

  it("copies a file into the app's data, and refuses one that is not there", async () => {
    await pushFile(instance, import.meta.filename, 'my-app/session.json');

    expect(guest.guestSpawn).toHaveBeenCalledWith(
      ['bash', expect.stringMatching(/guest\/push\.sh$/), 'my-app/session.json'],
      expect.objectContaining({ stdin: expect.objectContaining({ path: import.meta.filename }) }),
    );
    await expect(pushFile(instance, join(dir, 'missing'), 'a')).rejects.toThrow('does not exist');
  });

  it('presses keys, sends a lifecycle event and stops through the guest scripts', async () => {
    const task = recordingTask();

    await pressKeys(task, instance, ['Down', 'Enter']);
    await sendLifecycle(task, instance, 'pause');
    await stopSimulator(task, instance);

    expect(vi.mocked(guest.guestRun).mock.calls.map(([, command]) => command.slice(1))).toEqual([
      [expect.stringMatching(/key\.sh$/), 'Down', 'Enter'],
      [expect.stringMatching(/control\.sh$/), 'pause'],
      [expect.stringMatching(/stop\.sh$/)],
    ]);
  });
});
