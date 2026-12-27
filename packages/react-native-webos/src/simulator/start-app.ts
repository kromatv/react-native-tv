import { spawn, type ChildProcess } from 'node:child_process';
import {
  closeSync,
  existsSync,
  mkdirSync,
  openSync,
  readFileSync,
  rmSync,
  writeFileSync,
} from 'node:fs';
import { setTimeout as sleep } from 'node:timers/promises';
import { FixableError } from '../errors.ts';
import { lastLines } from '../exec.ts';
import { RUNTIME_CONFIG_FILE } from '../package/runtime-config.ts';
import { simulatorCommandLine, type SimulatorInstance } from './instance.ts';
import { instanceFiles, launcherIn, runtimeDir, runtimePath, type InstanceFiles } from './paths.ts';
import { runningPid, writeControl } from './running-app.ts';
import { markRuntimeUsed, stagedRuntime } from './runtimes.ts';
import { DEFAULT_SCREEN_SIZE, screenSize, type ScreenSize } from './screen-size.ts';
import { tvEnvironment, type TvEnvironment } from './tv-profile.ts';

const START_TIMEOUT_MS = 30_000;
const STOP_TIMEOUT_MS = 5000;
const POLL_MS = 10;
const LINES_OF_A_FAILED_START = 40;

/** How an app starts: the JSON a TV's app manager would launch it with, and the screen it gets. */
export interface StartOptions {
  readonly launchParams?: string;
  /** Kept from the instance's last start when left out. */
  readonly screen?: ScreenSize;
  readonly tv?: TvEnvironment;
}

function lastScreen(files: InstanceFiles): ScreenSize {
  if (!existsSync(files.screen)) return DEFAULT_SCREEN_SIZE;
  return screenSize(readFileSync(files.screen, 'utf8').trim()) ?? DEFAULT_SCREEN_SIZE;
}

function appEnvironment(files: InstanceFiles, screen: ScreenSize, tv: TvEnvironment) {
  return {
    RN_WEBOS_SIMULATOR_VIDEO: 'mpv',
    ...process.env,
    ...tv,
    RN_WEBOS_RESOURCE_DIR: runtimePath(files.app),
    RN_WEBOS_APP_DATA_DIR: runtimePath(files.appData),
    RN_WEBOS_SIMULATOR_CONTROL: files.control,
    RN_WEBOS_SIMULATOR_SCREEN: screen,
    RN_WEBOS_MODEL_NAME: 'Simulator',
    // An Ultra HD TV gives an app 1920x1080, a Full HD one 1280x720.
    RN_WEBOS_UHD: String(screen === DEFAULT_SCREEN_SIZE),
  };
}

function requireStaged(instance: SimulatorInstance, files: InstanceFiles): string {
  const key = stagedRuntime(files);
  const launcher = key === null ? null : launcherIn(runtimeDir(key));
  const staged = existsSync(`${files.app}/${RUNTIME_CONFIG_FILE}`);
  if (key === null || launcher === null || !staged || !existsSync(launcher)) {
    throw new FixableError(
      `No app is ready to start in instance ${instance.name}`,
      `Run \`${simulatorCommandLine('run', instance.name)}\` from the app first.`,
    );
  }
  markRuntimeUsed(key);
  return launcher;
}

function spawnApp(
  launcher: string,
  files: InstanceFiles,
  env: NodeJS.ProcessEnv,
  params: string[],
) {
  const log = openSync(files.log, 'w');
  try {
    const child = spawn(launcher, params, {
      cwd: files.dir,
      detached: true,
      windowsHide: true,
      env,
      stdio: ['ignore', log, log],
    });
    child.unref();
    return child;
  } finally {
    closeSync(log);
  }
}

/** Resolves once the app reads its control channel, which it makes once it shows something. */
async function waitUntilUp(instance: SimulatorInstance, child: ChildProcess): Promise<number> {
  const { log } = instanceFiles(instance.name);
  let launchError: Error | null = null;
  child.on('error', (error) => {
    launchError = error;
  });
  const deadline = Date.now() + START_TIMEOUT_MS;
  while (Date.now() < deadline) {
    const pid = runningPid(instance);
    if (pid !== null) return pid;
    if (launchError !== null) throw launchError;
    if (child.exitCode !== null || child.signalCode !== null) {
      const printed = lastLines(readFileSync(log, 'utf8'), LINES_OF_A_FAILED_START);
      throw new FixableError(
        `The app exited as it started:\n${printed.join('\n')}`,
        `Its log: ${log}`,
      );
    }
    await sleep(POLL_MS);
  }
  child.kill('SIGKILL');
  throw new FixableError(`The app is not up after ${START_TIMEOUT_MS / 1000} s`, `Its log: ${log}`);
}

// Windows has no SIGTERM: Node ends the process there and then.
function askToEnd(instance: SimulatorInstance, pid: number): void {
  if (process.platform === 'win32') writeControl(instance, 'exit');
  else process.kill(pid, 'SIGTERM');
}

/** Stops the app of `instance`, if one runs. */
export async function stopApp(instance: SimulatorInstance): Promise<void> {
  const pid = runningPid(instance);
  if (pid === null) return;
  askToEnd(instance, pid);
  const deadline = Date.now() + STOP_TIMEOUT_MS;
  while (runningPid(instance) !== null && Date.now() < deadline) await sleep(POLL_MS);
  if (runningPid(instance) !== null) process.kill(pid, 'SIGKILL');
}

/**
 * (Re)starts the app staged in `instance` and returns its process id once it
 * is up. Its output goes to the instance's `app.log`. No other instance is
 * touched.
 */
export async function startApp(
  instance: SimulatorInstance,
  { launchParams, screen, tv = tvEnvironment(undefined) }: StartOptions = {},
): Promise<number> {
  const files = instanceFiles(instance.name);
  const launcher = requireStaged(instance, files);
  await stopApp(instance);
  if (process.platform !== 'win32') rmSync(files.control, { force: true });
  mkdirSync(files.appData, { recursive: true });
  const size = screen ?? lastScreen(files);
  writeFileSync(files.screen, `${size}\n`);
  const params = launchParams === undefined ? [] : [launchParams];
  const child = spawnApp(launcher, files, appEnvironment(files, size, tv), params);
  if (child.pid !== undefined) writeFileSync(files.pid, `${child.pid}\n`);
  return waitUntilUp(instance, child);
}
