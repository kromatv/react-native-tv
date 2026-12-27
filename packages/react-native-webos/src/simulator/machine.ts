import { mkdirSync, realpathSync } from 'node:fs';
import { homedir } from 'node:os';
import { join } from 'node:path';
import type { AppProject } from '../app/app-project.ts';
import { cacheDir } from '../cache-dir.ts';
import { FixableError } from '../errors.ts';
import { findNativeLibraries } from '../libraries/find-native-libraries.ts';
import { PACKAGE_ROOT } from '../package-paths.ts';
import type { Task } from '../task.ts';
import { guestIsHere, guestRun, guestScript, SIMULATOR_DIR } from './guest.ts';
import {
  addMount,
  createInstance,
  deleteInstance,
  editInstance,
  instanceState,
  type InstanceState,
  type MountParams,
  requireLima,
  startInstance,
  stopInstance,
} from './lima.ts';
import { isWithin, mountRoot, requireNarrowMount } from './mount-root.ts';

const THIS_COMPUTER = '127.0.0.1';

/** What {@link ensureMachine} had to do: nothing on Linux, else what the VM needed. */
export type MachinePreparation = 'here' | 'created' | 'started' | 'running';

/** Fails with what to install unless this computer runs Linux or the simulator's VM. */
export function requireMachine(): void {
  if (!guestIsHere()) requireLima();
}

type Packages = 'all' | 'run';

function packagesOf(app: AppProject): Packages {
  return app.config.simulatorRuntimes === undefined ? 'all' : 'run';
}

async function requirePackages(task: Task, which: Packages): Promise<void> {
  task.progress('packages');
  const output = await guestRun(task, ['bash', guestScript('provision'), '--missing', which]);
  const missing = output.trim();
  if (missing === '') return;
  throw new FixableError(
    'The simulator needs packages this computer does not have',
    `sudo apt-get install -y --no-install-recommends ${missing}`,
  );
}

function simulatorMounts(app: AppProject): MountParams {
  const { reactNative, expoModulesCore, expoModulesJsi } = app.packages;
  const libraries = findNativeLibraries(app.root, [reactNative.dir]).libraries;
  const dirs = [
    PACKAGE_ROOT,
    reactNative.dir,
    expoModulesCore.dir,
    expoModulesJsi.dir,
    ...libraries.map((library) => library.dir),
  ];
  const root = mountRoot(dirs.map((dir) => realpathSync(dir)));
  requireNarrowMount(root, realpathSync(homedir()));
  return { ProjectDir: root, CacheDir: cacheDir() };
}

async function provisionVm(task: Task, which: Packages): Promise<void> {
  task.progress('packages');
  await guestRun(task, ['sudo', 'bash', guestScript('provision'), which]);
}

function mountsProject(state: InstanceState, projectDir: string): boolean {
  const mounts = state.config?.mounts ?? [];
  return mounts.some((mount) => isWithin(projectDir, mount.location));
}

async function remount(task: Task, state: InstanceState, params: MountParams): Promise<void> {
  if (state.status === 'Running') await stopInstance(task);
  if (state.param?.CacheDir !== params.CacheDir) {
    const projectDir = state.param?.ProjectDir ?? params.ProjectDir;
    await editInstance(task, { ProjectDir: projectDir, CacheDir: params.CacheDir });
  }
  if (!mountsProject(state, params.ProjectDir)) await addMount(task, params.ProjectDir);
}

/**
 * Makes the VM exist, mount what `app` builds from, run, and hold the packages
 * guest/provision.sh lists. Creating it downloads Ubuntu and installs them,
 * which takes a few minutes once. A project no mount holds yet, such as
 * another checkout, gets a mount of its own beside the others, so the projects
 * mounted before keep theirs; adding it restarts the VM once.
 */
async function ensureVm(task: Task, app: AppProject): Promise<MachinePreparation> {
  const params = simulatorMounts(app);
  mkdirSync(params.CacheDir, { recursive: true });
  const state = await instanceState();
  if (state === null) {
    task.progress('creating');
    await createInstance(task, join(SIMULATOR_DIR, 'lima.yaml'), params);
    task.progress('booting');
    await startInstance(task);
    await provisionVm(task, packagesOf(app));
    return 'created';
  }
  const mounted =
    mountsProject(state, params.ProjectDir) && state.param?.CacheDir === params.CacheDir;
  const running = mounted && state.status === 'Running';
  if (!running) {
    if (!mounted) await remount(task, state, params);
    task.progress('booting');
    await startInstance(task);
  }
  await provisionVm(task, packagesOf(app));
  return running ? 'running' : 'started';
}

/**
 * Makes the packages a runtime is compiled with present: installs them in a
 * Mac's VM, and fails with what to install where this computer lacks one.
 */
export async function requireBuildPackages(task: Task): Promise<void> {
  if (guestIsHere()) await requirePackages(task, 'all');
  else await provisionVm(task, 'all');
}

/**
 * Makes the Linux the simulator runs on ready for `app`: the VM of a Mac, or
 * this computer's packages, without the compilers where the app may run on a
 * runtime built elsewhere.
 */
export async function ensureMachine(task: Task, app: AppProject): Promise<MachinePreparation> {
  if (!guestIsHere()) return ensureVm(task, app);
  await requirePackages(task, packagesOf(app));
  return 'here';
}

/** Makes sure the VM of a Mac runs, for a command that needs no app. */
export async function requireRunningMachine(task: Task): Promise<void> {
  if (guestIsHere()) return;
  const state = await instanceState();
  if (state === null) {
    throw new FixableError(
      'The simulator VM does not exist yet',
      'Run `rn-webos simulator run` in your app: it creates the VM.',
    );
  }
  if (state.status !== 'Running') await startInstance(task);
}

/** This computer's address as the app reaches it, for its network log sink. */
export async function hostAddress(task: Task): Promise<string> {
  if (guestIsHere()) return THIS_COMPUTER;
  const output = await guestRun(task, ['getent', 'ahostsv4', 'host.lima.internal']);
  const address = output.trim().split(/\s+/)[0];
  if (!address) {
    throw new FixableError(
      'The simulator VM cannot resolve host.lima.internal, the address of this Mac',
      'Check the VM network: `limactl shell rn-webos-sim getent ahostsv4 host.lima.internal` should print an address.',
    );
  }
  return address;
}

/** Deletes the VM of a Mac, with every build and instance in it. */
export async function deleteMachine(task: Task): Promise<void> {
  if (guestIsHere()) {
    throw new FixableError(
      'The simulator has no VM on Linux',
      `Stop the instances with \`rn-webos simulator stop\`, then remove ~/rn-webos-simulator.`,
    );
  }
  await deleteInstance(task);
}
