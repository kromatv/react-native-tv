import {
  copyFileSync,
  existsSync,
  mkdirSync,
  readdirSync,
  readFileSync,
  utimesSync,
  writeFileSync,
} from 'node:fs';
import { dirname, join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { run } from '../exec.ts';
import { recordingTask } from '../fakes.fixtures.ts';
import { simulatorInstance } from './instance.ts';
import { instanceFiles, launcherIn, licensesIn, runtimeDir, runtimesDir } from './paths.ts';
import {
  installRuntime,
  isRuntimeBuilt,
  markRuntimeUsed,
  packRuntime,
  pruneRuntimes,
  runtimeKeys,
  runtimeLock,
  stagedRuntime,
} from './runtimes.ts';
import { FAKE_RUNTIME, fakeSimulator, type FakeSimulator } from './simulator.fixtures.ts';
import { thisSystem } from './system.ts';

const [OLD, NEW, BUILDING] = ['aaaaaaaaaaaa', 'bbbbbbbbbbbb', 'cccccccccccc'] as const;

let simulator: FakeSimulator;

function usedAt(key: string, seconds: number): void {
  simulator.build(key);
  markRuntimeUsed(key);
  utimesSync(join(runtimeDir(key), '.rn-tizen-used'), seconds, seconds);
}

function archiveTask() {
  return recordingTask(async (command) => {
    const [program, , , target = '', source = ''] = command;
    if (program === 'codesign') return '';
    if (!program?.endsWith('strip')) return run(command, { quiet: true });
    copyFileSync(source, target);
    return '';
  });
}

beforeEach(() => {
  simulator = fakeSimulator();
});

afterEach(async () => {
  await simulator.remove();
  vi.unstubAllEnvs();
});

describe('stagedRuntime', () => {
  it('is null where no app was staged and where the file holds no key', () => {
    const files = instanceFiles('ts');
    simulator.stage(simulator.instance, '../build');

    expect(stagedRuntime(files)).toBeNull();
    expect(stagedRuntime(instanceFiles('empty'))).toBeNull();
  });
});

describe('pruneRuntimes', () => {
  it('removes the builds no instance runs, except the last used', () => {
    usedAt(OLD, 1000);
    usedAt(NEW, 2000);

    expect(pruneRuntimes({ newest: 1, usedWithinMs: 0 })).toEqual([OLD]);
    expect(runtimeKeys().sort()).toEqual([FAKE_RUNTIME, NEW]);
  });

  it('leaves those used lately and those being built', () => {
    usedAt(NEW, Date.now() / 1000);
    usedAt(BUILDING, 1000);
    writeFileSync(runtimeLock(BUILDING), String(process.pid));

    expect(pruneRuntimes({ newest: 0, usedWithinMs: 60_000 })).toEqual([]);
  });

  it('has nothing to remove where nothing was built', async () => {
    await simulator.remove();

    expect(pruneRuntimes({ newest: 0, usedWithinMs: 0 })).toEqual([]);
  });
});

describe('packRuntime and installRuntime', () => {
  it('carry a build, the libraries beside it and their licences to another computer', async () => {
    const archive = join(simulator.home, 'dist', 'runtime.tar.gz');
    writeFileSync(join(dirname(launcherIn(runtimeDir(FAKE_RUNTIME))), 'libefl-one.so.1'), 'evas');

    await packRuntime(archiveTask(), FAKE_RUNTIME, archive, thisSystem());
    await installRuntime(archiveTask(), NEW, archive);

    const installed = launcherIn(runtimeDir(NEW));
    expect(readFileSync(installed, 'utf8')).toBe(
      readFileSync(launcherIn(runtimeDir(FAKE_RUNTIME)), 'utf8'),
    );
    expect(readFileSync(join(dirname(installed), 'libefl-one.so.1'), 'utf8')).toBe('evas');
    expect(readFileSync(join(licensesIn(runtimeDir(NEW)), 'COPYING'), 'utf8')).toBe('Evas is free');
    expect(existsSync(join(runtimeDir(NEW), 'THIRD_PARTY_NOTICES.md'))).toBe(true);
    expect(readdirSync(runtimesDir()).sort()).toEqual([FAKE_RUNTIME, NEW]);
  });

  it("carry a build for Windows, stripped by its own compiler's tool", async () => {
    const windows = { platform: 'win32', arch: 'x64' } as const;
    const archive = join(simulator.home, 'windows.tar.gz');
    const built = launcherIn(runtimeDir(FAKE_RUNTIME), windows);
    writeFileSync(built, 'runtime');
    writeFileSync(join(dirname(built), 'libefl-one-1.dll'), 'angle');
    const task = archiveTask();

    await packRuntime(task, FAKE_RUNTIME, archive, windows);

    const listed = await run(['tar', '-tzf', archive], { quiet: true });
    expect(listed).toContain('app/rn-tizen-simulator.exe');
    expect(listed).toContain('app/libefl-one-1.dll');
    expect(task.commands[0]?.[0]).toMatch(/llvm-mingw.*llvm-strip$/);
  });

  it('refuse an archive that holds no runtime', async () => {
    const archive = join(simulator.home, 'other.tar.gz');
    mkdirSync(join(simulator.home, 'other'));
    await run(['tar', '-czf', archive, '-C', join(simulator.home, 'other'), '.'], { quiet: true });

    await expect(installRuntime(archiveTask(), NEW, archive)).rejects.toThrow(
      'holds no simulator runtime',
    );
    expect(isRuntimeBuilt(NEW)).toBe(false);
    expect(existsSync(runtimeDir(NEW))).toBe(false);
    expect(readdirSync(runtimesDir())).toEqual([FAKE_RUNTIME]);
  });
});

describe('the instances of a simulator', () => {
  it('ignores what is no instance', () => {
    simulator.stage(simulatorInstance('ui'), FAKE_RUNTIME);
    mkdirSync(join(simulator.home, 'instances', '.trash'));

    expect(pruneRuntimes({ newest: 0, usedWithinMs: 0 })).toEqual([]);
  });
});
