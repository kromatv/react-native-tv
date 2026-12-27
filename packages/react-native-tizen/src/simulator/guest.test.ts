import { EventEmitter } from 'node:events';
import { PassThrough } from 'node:stream';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { CommandError } from '../exec.ts';
import { recordingTask } from '../fakes.fixtures.ts';
import { guestIsHere, guestRun, guestSpawn } from './guest.ts';

const spawned: { program: string; args: readonly string[] }[] = [];
let exitCode = 0;

vi.mock('./lima.ts', () => ({
  limaShell: (words: readonly string[]) => ['limactl', 'shell', ...words],
}));
vi.mock('node:child_process', () => ({
  spawn: vi.fn((program: string, args: readonly string[]) => {
    spawned.push({ program, args });
    const child = Object.assign(new EventEmitter(), { stdin: new PassThrough() });
    setImmediate(() => child.emit('close', exitCode));
    return child;
  }),
}));

function onPlatform(platform: NodeJS.Platform): void {
  vi.spyOn(process, 'platform', 'get').mockReturnValue(platform);
}

beforeEach(() => {
  spawned.length = 0;
  exitCode = 0;
});

afterEach(() => {
  vi.restoreAllMocks();
});

describe('guestIsHere', () => {
  it.each([
    ['linux', true],
    ['darwin', false],
  ] as const)('on %s is %s', (platform, here) => {
    onPlatform(platform);

    expect(guestIsHere()).toBe(here);
  });
});

describe('guestRun', () => {
  it('runs the command on this computer when it is Linux', async () => {
    onPlatform('linux');
    const task = recordingTask();

    await guestRun(task, ['bash', 'run.sh'], { A: '1' });

    expect(task.commands).toEqual([['env', 'A=1', 'bash', 'run.sh']]);
  });

  it('runs the command in the VM on a Mac', async () => {
    onPlatform('darwin');
    const task = recordingTask();

    await guestRun(task, ['bash', 'run.sh'], { A: '1' });

    expect(task.commands).toEqual([['limactl', 'shell', 'env', 'A=1', 'bash', 'run.sh']]);
  });
});

describe('guestSpawn', () => {
  beforeEach(() => onPlatform('linux'));

  it('resolves when the command exits 0', async () => {
    await guestSpawn(['bash', 'logs.sh']);

    expect(spawned).toEqual([{ program: 'env', args: ['bash', 'logs.sh'] }]);
  });

  it('pipes stdin into the command', async () => {
    const stdin = new PassThrough();
    const pipe = vi.spyOn(stdin, 'pipe');

    await guestSpawn(['bash', 'stage.sh'], { stdin });

    expect(pipe).toHaveBeenCalledTimes(1);
  });

  it('fails as a command error when the command exits non-zero', async () => {
    exitCode = 3;

    await expect(guestSpawn(['bash', 'screenshot.sh'])).rejects.toBeInstanceOf(CommandError);
  });
});
