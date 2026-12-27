import { spawn, type StdioOptions } from 'node:child_process';
import { join } from 'node:path';
import type { Readable } from 'node:stream';
import { fileURLToPath } from 'node:url';
import { CommandError } from '../exec.ts';
import type { Task } from '../task.ts';
import { limaShell } from './lima.ts';

/** The VM definition, guest scripts, shims, launcher and viewer. */
export const SIMULATOR_DIR = fileURLToPath(new URL('../../simulator', import.meta.url));

/** Where a guest command's standard streams come from and go to, and its environment. */
export interface GuestStreams {
  readonly stdin?: Readable;
  readonly stdout?: number | 'inherit';
  readonly env?: Readonly<Record<string, string>>;
}

/** Whether the guest is this computer, which runs Linux itself, and not a VM on a Mac. */
export function guestIsHere(): boolean {
  return process.platform === 'linux';
}

/** The path of guest/<name>.sh, the same in the guest. */
export function guestScript(name: string): string {
  return join(SIMULATOR_DIR, 'guest', `${name}.sh`);
}

function guestCommand(command: readonly string[], env: Readonly<Record<string, string>>): string[] {
  const assignments = Object.entries(env).map(([name, value]) => `${name}=${value}`);
  const words = ['env', ...assignments, ...command];
  return guestIsHere() ? words : limaShell(words);
}

/** Runs `command` in the guest as a task step: quiet unless `--verbose`, its output in any error. */
export function guestRun(
  task: Task,
  command: readonly string[],
  env: Readonly<Record<string, string>> = {},
  onLine?: (line: string) => void,
): Promise<string> {
  return task.run(guestCommand(command, env), { onLine });
}

/** Runs `command` in the guest with its streams wired to this process's as given; stderr is inherited. */
export function guestSpawn(command: readonly string[], streams: GuestStreams = {}): Promise<void> {
  const shell = guestCommand(command, streams.env ?? {});
  const stdio: StdioOptions = [
    streams.stdin ? 'pipe' : 'ignore',
    streams.stdout ?? 'inherit',
    'inherit',
  ];
  return new Promise((resolve, reject) => {
    const [program = '', ...args] = shell;
    const child = spawn(program, args, { stdio });
    if (streams.stdin && child.stdin) streams.stdin.pipe(child.stdin);
    child.on('error', reject);
    child.on('close', (exitCode) => {
      if (exitCode === 0) resolve();
      else reject(new CommandError(shell, exitCode, ''));
    });
  });
}
