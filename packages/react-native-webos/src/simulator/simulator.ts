import { copyFileSync, existsSync, mkdirSync, renameSync, rmSync } from 'node:fs';
import { dirname, join, normalize, resolve } from 'node:path';
import { setTimeout as sleep } from 'node:timers/promises';
import { UsageError } from '../cli/command.ts';
import { FixableError } from '../errors.ts';
import type { SimulatorInstance } from './instance.ts';
import { instanceFiles } from './paths.ts';
import { writeControl } from './running-app.ts';

const SCREENSHOT_TIMEOUT_MS = 10_000;
const SCREENSHOT_POLL_MS = 5;
const KEY_GAP_MS = 100;
const KEY_PRESS_MS = 20;

/** A lifecycle event the simulator delivers to the app, as a TV would. */
export type LifecycleCommand = 'pause' | 'resume' | 'exit';

/** What the remote's pointer does: where it goes, its button, its wheel. */
export type PointerCommand =
  | { readonly type: 'move'; readonly x: number; readonly y: number }
  | { readonly type: 'down' | 'up' | 'leave' }
  | { readonly type: 'wheel'; readonly notches: number };

/**
 * Writes one line to the control channel of the app in `instance`: the command
 * and its arguments, which `runtime/host/src/platform/SimulatorControl.h` lists.
 */
export function sendControl(
  instance: SimulatorInstance,
  command: string,
  args: readonly string[] = [],
): void {
  if ([command, ...args].some((word) => /[\r\n]/.test(word))) {
    throw new UsageError(`The ${command} argument cannot hold a line break`, 'simulator');
  }
  writeControl(instance, [command, ...args].join(' '));
}

export function sendLifecycle(instance: SimulatorInstance, command: LifecycleCommand): void {
  sendControl(instance, command);
}

export function openUrl(instance: SimulatorInstance, url: string): void {
  sendControl(instance, 'open-url', [url]);
}

/** Moves the remote's pointer in `instance`, presses its button or turns its wheel. */
export function sendPointer(
  instance: SimulatorInstance,
  commands: readonly PointerCommand[],
): void {
  for (const command of commands) {
    if (command.type === 'move') {
      sendControl(instance, 'pointer-move', [String(command.x), String(command.y)]);
    } else if (command.type === 'wheel') {
      sendControl(instance, 'pointer-wheel', [String(command.notches)]);
    } else {
      sendControl(instance, `pointer-${command.type}`);
    }
  }
}

function parseKey(key: string): { readonly name: string; readonly holdMs: number | null } {
  const [name = '', hold] = key.split(':', 2);
  if (hold === undefined) return { name, holdMs: null };
  if (/^\d+$/.test(hold)) return { name, holdMs: Number(hold) };
  throw new UsageError(`Not a hold in milliseconds: ${key}`, 'simulator');
}

/** Presses remote keys on the app in `instance`, in order; `<key>:<milliseconds>` holds one that long. */
export async function pressKeys(
  instance: SimulatorInstance,
  keys: readonly string[],
): Promise<void> {
  for (const { name, holdMs } of keys.map(parseKey)) {
    if (holdMs === null) sendControl(instance, 'key', [name]);
    else sendControl(instance, 'key-hold', [name, String(holdMs)]);
    await sleep((holdMs ?? KEY_PRESS_MS) + KEY_GAP_MS);
  }
}

/** Saves the screen of `instance` as a PNG at `path` and returns its absolute path. */
export async function saveScreenshot(instance: SimulatorInstance, path: string): Promise<string> {
  const target = resolve(path);
  const drawn = join(instanceFiles(instance.name).dir, `screenshot-${process.pid}.png`);
  rmSync(drawn, { force: true });
  sendControl(instance, 'screenshot', [drawn]);
  const deadline = Date.now() + SCREENSHOT_TIMEOUT_MS;
  while (!existsSync(drawn)) {
    if (Date.now() > deadline) {
      throw new FixableError(
        `The app drew no screenshot in ${SCREENSHOT_TIMEOUT_MS / 1000} s`,
        `Its log: ${instanceFiles(instance.name).log}`,
      );
    }
    await sleep(SCREENSHOT_POLL_MS);
  }
  mkdirSync(dirname(target), { recursive: true });
  copyFileSync(drawn, target);
  rmSync(drawn);
  return target;
}

/** Copies the file at `source` to `path` in the data directory of the app in `instance`. */
export function pushFile(instance: SimulatorInstance, source: string, path: string): void {
  if (!existsSync(source)) {
    throw new FixableError(`The file ${source} does not exist`, 'Check the path to copy from.');
  }
  const inside = normalize(path);
  if (inside.startsWith('..')) {
    throw new UsageError(`Not a path in the app's data: ${path}`, 'simulator');
  }
  const target = join(instanceFiles(instance.name).appData, 'data', inside);
  mkdirSync(dirname(target), { recursive: true });
  copyFileSync(source, `${target}.partial`);
  renameSync(`${target}.partial`, target);
}
