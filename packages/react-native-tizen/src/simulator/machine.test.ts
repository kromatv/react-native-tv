import { mkdirSync, mkdtempSync, realpathSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { fakeApp } from '../app/app.fixtures.ts';
import { FixableError } from '../errors.ts';
import { recordingTask } from '../fakes.fixtures.ts';
import { PACKAGE_ROOT } from '../package-paths.ts';
import { guestIsHere, guestRun } from './guest.ts';
import * as lima from './lima.ts';
import {
  deleteMachine,
  ensureMachine,
  hostAddress,
  requireBuildPackages,
  requireMachine,
  requireRunningMachine,
} from './machine.ts';

vi.mock('./guest.ts', async (importOriginal) => ({
  ...(await importOriginal<typeof import('./guest.ts')>()),
  guestIsHere: vi.fn(),
  guestRun: vi.fn(async () => ''),
}));
vi.mock('./lima.ts', () => ({
  addMount: vi.fn(),
  createInstance: vi.fn(),
  deleteInstance: vi.fn(),
  editInstance: vi.fn(),
  instanceState: vi.fn(),
  requireLima: vi.fn(),
  startInstance: vi.fn(),
  stopInstance: vi.fn(),
}));

let dir: string;

function projectApp(tizen: Record<string, unknown> = {}) {
  const root = join(dir, 'app');
  mkdirSync(root);
  writeFileSync(join(root, 'package.json'), '{"name":"app"}');
  return fakeApp(root, tizen);
}

beforeEach(() => {
  dir = realpathSync(mkdtempSync(join(PACKAGE_ROOT, 'node_modules', '.rn-tizen-machine-test-')));
  vi.stubEnv('RN_TIZEN_CACHE_DIR', join(dir, 'cache'));
  vi.mocked(guestIsHere).mockReturnValue(false);
});

afterEach(() => {
  rmSync(dir, { recursive: true, force: true });
  vi.clearAllMocks();
  vi.unstubAllEnvs();
});

describe('a Linux computer', () => {
  beforeEach(() => {
    vi.mocked(guestIsHere).mockReturnValue(true);
    vi.mocked(guestRun).mockResolvedValue('');
  });

  it('runs the simulator itself, once it has the packages', async () => {
    const task = recordingTask();

    requireMachine();

    expect(await ensureMachine(task, projectApp())).toBe('here');
    expect(guestRun).toHaveBeenCalledWith(task, [
      'bash',
      expect.stringMatching(/guest\/provision\.sh$/),
      '--missing',
      'all',
    ]);
    expect(lima.requireLima).not.toHaveBeenCalled();
    expect(lima.instanceState).not.toHaveBeenCalled();
  });

  it('needs no compiler for an app whose runtimes are published, until it compiles one', async () => {
    const task = recordingTask();
    const app = projectApp({ simulatorRuntimes: 'https://example.org/runtimes' });

    await ensureMachine(task, app);
    await requireBuildPackages(task);

    const asked = vi.mocked(guestRun).mock.calls.map(([, command]) => command.at(-1));
    expect(asked).toEqual(['run', 'all']);
  });

  it('says how to install the packages it lacks', async () => {
    vi.mocked(guestRun).mockResolvedValue('ccache xvfb ');

    await expect(ensureMachine(recordingTask(), projectApp())).rejects.toMatchObject({
      hint: 'sudo apt-get install -y --no-install-recommends ccache xvfb',
    });
  });

  it('has nothing to start, and is where the app reaches the logs', async () => {
    await requireRunningMachine(recordingTask());

    expect(lima.instanceState).not.toHaveBeenCalled();
    expect(await hostAddress(recordingTask())).toBe('127.0.0.1');
  });

  it('has no VM to delete', async () => {
    await expect(deleteMachine(recordingTask())).rejects.toBeInstanceOf(FixableError);
    expect(lima.deleteInstance).not.toHaveBeenCalled();
  });
});

describe('a Mac', () => {
  it('installs no compiler in its VM for an app whose runtimes are published, until it compiles one', async () => {
    vi.mocked(lima.instanceState).mockResolvedValue(null);
    const task = recordingTask();

    await ensureMachine(task, projectApp({ simulatorRuntimes: 'https://example.org/runtimes' }));
    await requireBuildPackages(task);

    const installed = vi.mocked(guestRun).mock.calls.map(([, command]) => command.at(-1));
    expect(installed).toEqual(['run', 'all']);
  });

  it('needs Lima', () => {
    requireMachine();

    expect(lima.requireLima).toHaveBeenCalled();
  });

  it('deletes its VM', async () => {
    await deleteMachine(recordingTask());

    expect(lima.deleteInstance).toHaveBeenCalled();
  });

  it('finds the address of a Mac as its VM sees it', async () => {
    vi.mocked(guestRun).mockResolvedValue('192.168.5.2 STREAM host.lima.internal\n');

    expect(await hostAddress(recordingTask())).toBe('192.168.5.2');
  });

  it('says how to check the VM network when it cannot', async () => {
    vi.mocked(guestRun).mockResolvedValue('\n');

    await expect(hostAddress(recordingTask())).rejects.toBeInstanceOf(FixableError);
  });
});

describe('ensureMachine', () => {
  it('creates, starts and provisions a VM that does not exist', async () => {
    vi.mocked(lima.instanceState).mockResolvedValue(null);
    const task = recordingTask();

    expect(await ensureMachine(task, projectApp())).toBe('created');
    expect(lima.createInstance).toHaveBeenCalledWith(
      task,
      expect.stringMatching(/lima\.yaml$/),
      expect.objectContaining({ CacheDir: join(dir, 'cache') }),
    );
    expect(lima.startInstance).toHaveBeenCalled();
    expect(guestRun).toHaveBeenCalledWith(task, [
      'sudo',
      'bash',
      expect.stringMatching(/guest\/provision\.sh$/),
      'all',
    ]);
  });

  it('only provisions a running VM that already mounts the project', async () => {
    vi.mocked(lima.instanceState).mockResolvedValue({
      status: 'Running',
      param: { CacheDir: join(dir, 'cache') },
      config: { mounts: [{ location: '/' }] },
    });

    expect(await ensureMachine(recordingTask(), projectApp())).toBe('running');
    expect(lima.startInstance).not.toHaveBeenCalled();
    expect(lima.addMount).not.toHaveBeenCalled();
  });

  it('stops the VM to mount a project it does not mount yet, then starts it', async () => {
    vi.mocked(lima.instanceState).mockResolvedValue({
      status: 'Running',
      param: { CacheDir: '/old/cache', ProjectDir: '/old' },
      config: { mounts: [{ location: '/old' }] },
    });

    expect(await ensureMachine(recordingTask(), projectApp())).toBe('started');
    expect(lima.stopInstance).toHaveBeenCalled();
    expect(lima.editInstance).toHaveBeenCalledWith(expect.anything(), {
      ProjectDir: '/old',
      CacheDir: join(dir, 'cache'),
    });
    expect(lima.addMount).toHaveBeenCalled();
    expect(lima.startInstance).toHaveBeenCalled();
  });

  it("mounts the app's native libraries with the rest", async () => {
    vi.mocked(lima.instanceState).mockResolvedValue(null);
    const app = projectApp();
    writeFileSync(join(app.root, 'package.json'), '{"name":"app","dependencies":{"svg":"1"}}');
    mkdirSync(join(app.root, 'node_modules', 'svg'), { recursive: true });
    writeFileSync(
      join(app.root, 'node_modules', 'svg', 'package.json'),
      JSON.stringify({
        name: 'svg',
        version: '1.0.0',
        codegenConfig: { name: 'svg', type: 'components', jsSrcsDir: 'src' },
      }),
    );

    await ensureMachine(recordingTask(), app);

    expect(lima.createInstance).toHaveBeenCalledWith(
      expect.anything(),
      expect.anything(),
      expect.objectContaining({ ProjectDir: realpathSync(PACKAGE_ROOT) }),
    );
  });

  it('refuses to mount a directory that holds the home directory', async () => {
    const app = fakeApp(tmpdir());

    await expect(ensureMachine(recordingTask(), app)).rejects.toBeInstanceOf(FixableError);
  });
});

describe('requireRunningMachine', () => {
  it('says how to create a VM that does not exist', async () => {
    vi.mocked(lima.instanceState).mockResolvedValue(null);

    await expect(requireRunningMachine(recordingTask())).rejects.toThrow(
      'The simulator VM does not exist yet',
    );
  });

  it('starts a stopped VM', async () => {
    vi.mocked(lima.instanceState).mockResolvedValue({ status: 'Stopped' });

    await requireRunningMachine(recordingTask());

    expect(lima.startInstance).toHaveBeenCalled();
  });
});
