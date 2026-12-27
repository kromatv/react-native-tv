import { EventEmitter } from 'node:events';
import { PassThrough } from 'node:stream';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { findProgram } from '../doctor/find-program.ts';
import { recordingTask } from '../fakes.fixtures.ts';
import {
  addMount,
  createInstance,
  deleteInstance,
  editInstance,
  instanceState,
  limaShell,
  requireLima,
  startInstance,
  stopInstance,
} from './lima.ts';

const LIMACTL = '/opt/homebrew/bin/limactl';

let exitCode = 0;
let stdout = '';

vi.mock('../doctor/find-program.ts', () => ({ findProgram: vi.fn() }));
vi.mock('node:child_process', () => ({
  spawn: vi.fn(() => {
    const child = Object.assign(new EventEmitter(), {
      stdout: new PassThrough(),
    });
    setImmediate(() => {
      child.stdout.end(stdout);
      child.emit('close', exitCode);
    });
    return child;
  }),
}));

beforeEach(() => {
  vi.mocked(findProgram).mockReturnValue(LIMACTL);
  exitCode = 0;
  stdout = '';
});

afterEach(() => {
  vi.clearAllMocks();
  vi.restoreAllMocks();
});

describe('requireLima', () => {
  it('says how to install Lima when limactl is missing', () => {
    vi.spyOn(process, 'arch', 'get').mockReturnValue('arm64');
    vi.mocked(findProgram).mockReturnValue(null);

    expect(() => requireLima()).toThrow('Lima is not installed');
  });

  it('refuses a Mac without an Apple chip', () => {
    vi.spyOn(process, 'arch', 'get').mockReturnValue('x64');

    expect(() => requireLima()).toThrow('simulator runs on Linux and on Apple silicon Macs');
  });
});

describe('limaShell', () => {
  it('runs the words in the VM, through the limactl it finds in Homebrew or on PATH', () => {
    expect(limaShell(['bash', 'run.sh'])).toEqual([
      LIMACTL,
      'shell',
      '--workdir',
      '/',
      'rn-tizen-sim',
      'bash',
      'run.sh',
    ]);
    expect(findProgram).toHaveBeenCalledWith('limactl', ['/opt/homebrew/bin']);
  });
});

describe('instanceState', () => {
  it('reads the state limactl list prints', async () => {
    stdout = '{"status":"Running","param":{"CacheDir":"/c"},"config":{"mounts":[]}}\n';

    expect(await instanceState()).toEqual({
      status: 'Running',
      param: { CacheDir: '/c' },
      config: { mounts: [] },
    });
  });

  it('is null for a VM limactl does not know', async () => {
    exitCode = 1;

    expect(await instanceState()).toBeNull();
  });
});

describe('the VM lifecycle', () => {
  it('creates, edits, mounts, starts, stops and deletes the VM by name', async () => {
    const task = recordingTask();
    const params = { ProjectDir: '/p', CacheDir: '/c' };

    await createInstance(task, '/lima.yaml', params);
    await editInstance(task, params);
    await addMount(task, '/q');
    await startInstance(task);
    await stopInstance(task);
    await deleteInstance(task);

    expect(task.commands.map((command) => command[1])).toEqual([
      'create',
      'edit',
      'edit',
      'start',
      'stop',
      'delete',
    ]);
    expect(task.commands[0]).toContain('.param.ProjectDir = "/p" | .param.CacheDir = "/c"');
    expect(task.commands[2]).toContain('.mounts += [{"location":"/q","writable":false}]');
  });
});
