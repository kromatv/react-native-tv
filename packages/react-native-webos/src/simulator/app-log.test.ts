import { appendFileSync, mkdirSync, writeFileSync } from 'node:fs';
import { setTimeout as sleep } from 'node:timers/promises';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { untilInterrupted } from '../cli/log-level-option.ts';
import { captureProcessOutput } from '../fakes.fixtures.ts';
import { llvmFrameResolver } from '../logs/llvm-symbolizer.ts';
import { crashReport, printLog } from './app-log.ts';
import { atosFrameResolver } from './atos.ts';
import { simulatorInstance } from './instance.ts';
import { instanceFiles } from './paths.ts';
import { fakeSimulator, type FakeSimulator } from './simulator.fixtures.ts';

vi.mock('../cli/log-level-option.ts', async (importOriginal) => ({
  ...(await importOriginal<typeof import('../cli/log-level-option.ts')>()),
  untilInterrupted: vi.fn(async () => undefined),
}));
vi.mock('../logs/llvm-symbolizer.ts', () => ({ llvmFrameResolver: vi.fn(() => null) }));
vi.mock('./atos.ts', () => ({ atosFrameResolver: vi.fn(() => null) }));

let simulator: FakeSimulator;
let log: string;

function crashed(report: string): void {
  writeFileSync(log, `[info] up\n${JSON.stringify({ level: 'error', message: report })}\n`);
}

beforeEach(() => {
  simulator = fakeSimulator();
  log = instanceFiles('ts').log;
});

afterEach(async () => {
  await simulator.remove();
  vi.clearAllMocks();
  vi.unstubAllEnvs();
});

describe('printLog', () => {
  it('prints the last lines asked for', async () => {
    writeFileSync(log, 'one\ntwo\nthree\n');
    const output = captureProcessOutput();

    await printLog(simulator.instance, { lines: 2, follow: false });

    expect(output.stdout()).toBe('two\nthree\n');
    expect(untilInterrupted).not.toHaveBeenCalled();
  });

  it('follows what the app adds, and the log of its next start', async () => {
    writeFileSync(log, 'one\n');
    const output = captureProcessOutput();
    vi.mocked(untilInterrupted).mockImplementation(async () => {
      appendFileSync(log, 'two\n');
      await sleep(200);
      writeFileSync(log, 'new\n');
      await sleep(200);
    });

    await printLog(simulator.instance, { lines: 0, follow: true });

    expect(output.stdout()).toBe('two\nnew\n');
  });

  it('prints nothing for an app that never started', async () => {
    mkdirSync(instanceFiles('idle').dir);
    const output = captureProcessOutput();

    await printLog(simulatorInstance('idle'), { lines: 10, follow: false });

    expect(output.stdout()).toBe('');
  });
});

describe('crashReport', () => {
  it('says so when the app has not crashed', () => {
    writeFileSync(log, '[info] Native crash: none\n');

    expect(crashReport(simulator.instance)).toBe('The app in instance ts has not crashed.');
  });

  it('names the functions the last crash was in', () => {
    vi.mocked(llvmFrameResolver).mockReturnValue(() => ['main']);
    vi.mocked(atosFrameResolver).mockReturnValue(() => ['main']);
    crashed('Native crash: SIGSEGV at 0x0\n#0 react-native-webos+0x1a');

    expect(crashReport(simulator.instance)).toBe(
      'Native crash: SIGSEGV at 0x0\n#0 react-native-webos+0x1a  main',
    );
  });

  it('is the bare report where no tool here can name them', () => {
    vi.mocked(llvmFrameResolver).mockReturnValue(null);
    crashed('Native crash: SIGABRT at 0x1');
    simulator.stage(simulator.instance, 'none');

    expect(crashReport(simulator.instance)).toBe('Native crash: SIGABRT at 0x1');
  });
});
