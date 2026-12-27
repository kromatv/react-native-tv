import { closeSync, createReadStream, existsSync, mkdirSync, openSync, renameSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { UsageError } from '../cli/command.ts';
import { FixableError } from '../errors.ts';
import type { Task } from '../task.ts';
import { guestRun, guestScript, guestSpawn } from './guest.ts';
import { instanceEnv, type SimulatorInstance } from './instance.ts';
import type { TvEnvironment } from './tv-profile.ts';

/** A lifecycle event the launcher delivers to the app, as a TV would. */
export type LifecycleCommand = 'pause' | 'resume' | 'exit';

/** Runs guest/<name>.sh on `instance` as a task step, and returns what it printed. */
export function runInstanceScript(
  task: Task,
  instance: SimulatorInstance,
  name: string,
  args: readonly string[] = [],
): Promise<string> {
  return guestRun(task, ['bash', guestScript(name), ...args], instanceEnv(instance));
}

/**
 * (Re)starts the app staged in `instance` and returns its process id once its
 * window is up, behaving as `tv`. No other instance is touched.
 */
export async function startApp(
  task: Task,
  instance: SimulatorInstance,
  tv: TvEnvironment,
): Promise<number> {
  const environment = { ...instanceEnv(instance), ...tv };
  const output = await guestRun(task, ['bash', guestScript('run')], environment);
  return Number(output.trim().split('\n').at(-1));
}

/** Saves the screen of `instance` as a PNG at `path` and returns its absolute path. */
export async function saveScreenshot(instance: SimulatorInstance, path: string): Promise<string> {
  const target = resolve(path);
  mkdirSync(dirname(target), { recursive: true });
  const partial = `${target}.partial`;
  const fd = openSync(partial, 'w');
  try {
    await guestSpawn(['bash', guestScript('screenshot')], {
      stdout: fd,
      env: instanceEnv(instance),
    });
  } finally {
    closeSync(fd);
  }
  renameSync(partial, target);
  return target;
}

/** Copies the file at `source` to `path` in the data directory of the app in `instance`. */
export async function pushFile(
  instance: SimulatorInstance,
  source: string,
  path: string,
): Promise<void> {
  if (!existsSync(source)) {
    throw new FixableError(`The file ${source} does not exist`, 'Check the path to copy from.');
  }
  await guestSpawn(['bash', guestScript('push'), path], {
    stdin: createReadStream(source),
    env: instanceEnv(instance),
  });
}

export async function pressKeys(
  task: Task,
  instance: SimulatorInstance,
  keys: readonly string[],
): Promise<void> {
  await runInstanceScript(task, instance, 'key', keys);
}

export async function sendLifecycle(
  task: Task,
  instance: SimulatorInstance,
  command: LifecycleCommand,
): Promise<void> {
  await runInstanceScript(task, instance, 'control', [command]);
}

export async function openUrl(task: Task, instance: SimulatorInstance, url: string): Promise<void> {
  await sendControl(task, instance, 'open-url', url);
}

/**
 * Hands the app in `instance` what only a TV's own services send: a Smart Hub
 * tile press (`tile <url>`) or a voice command as the shell builds it
 * (`voice <json>`).
 */
export async function sendControl(
  task: Task,
  instance: SimulatorInstance,
  command: 'open-url' | 'tile' | 'voice',
  argument: string,
): Promise<void> {
  if (/[\r\n]/.test(argument)) {
    throw new UsageError(`The ${command} argument cannot hold a line break`, 'simulator');
  }
  await runInstanceScript(task, instance, 'control', [command, argument]);
}

/** Prints the log of the app in `instance` to this terminal, and follows it when asked. */
export function printLog(
  instance: SimulatorInstance,
  options: { readonly lines: number; readonly follow: boolean },
): Promise<void> {
  const follow = options.follow ? ['-f'] : [];
  return guestSpawn(['bash', guestScript('logs'), '-n', String(options.lines), ...follow], {
    env: instanceEnv(instance),
  });
}

/** The symbolized backtrace of every thread at the last crash of the app in `instance`. */
export function crashReport(task: Task, instance: SimulatorInstance): Promise<string> {
  return runInstanceScript(task, instance, 'crash');
}

/** Stops the app, the viewer and the virtual screen of `instance`; the VM and every other instance keep running. */
export async function stopSimulator(task: Task, instance: SimulatorInstance): Promise<void> {
  await runInstanceScript(task, instance, 'stop');
}
