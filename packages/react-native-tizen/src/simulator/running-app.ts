import { closeSync, constants, openSync, readFileSync, writeSync } from 'node:fs';
import { hasErrorCode } from '../error-code.ts';
import { FixableError } from '../errors.ts';
import { simulatorCommandLine, type SimulatorInstance } from './instance.ts';
import { instanceFiles } from './paths.ts';

const BUSY_POLL_MS = 2;
const BUSY_ATTEMPTS = 500;

const neverWoken = new Int32Array(new SharedArrayBuffer(Int32Array.BYTES_PER_ELEMENT));

/**
 * Opens the control channel of `instance` to write to; null where no running
 * app reads it. Windows' named pipe takes one writer at a time, and says it is
 * busy until the app is done with the last.
 */
function openControl(instance: SimulatorInstance): number | null {
  const { control } = instanceFiles(instance.name);
  for (let attempt = 0; attempt < BUSY_ATTEMPTS; attempt += 1) {
    try {
      return openSync(control, constants.O_WRONLY | constants.O_NONBLOCK);
    } catch (error) {
      if (!hasErrorCode(error, 'EBUSY')) return null;
      Atomics.wait(neverWoken, 0, 0, BUSY_POLL_MS);
    }
  }
  return null;
}

/** The process id the app of `instance` was last started with, running or not. */
export function lastPid(instance: SimulatorInstance): number | null {
  try {
    const pid = Number(readFileSync(instanceFiles(instance.name).pid, 'utf8'));
    return Number.isInteger(pid) && pid > 0 ? pid : null;
  } catch {
    return null;
  }
}

/**
 * The process id of the app running in `instance`, or null. An app that runs
 * reads its control channel, so a number another program took since is not one.
 */
export function runningPid(instance: SimulatorInstance): number | null {
  const control = openControl(instance);
  if (control === null) return null;
  closeSync(control);
  return lastPid(instance);
}

/** Writes `line` to the app running in `instance`; `simulator/launcher/Control.h` lists what it can be. */
export function writeControl(instance: SimulatorInstance, line: string): void {
  const control = openControl(instance);
  if (control === null) {
    throw new FixableError(
      `No app is running in instance ${instance.name}`,
      `Start one: \`${simulatorCommandLine('run', instance.name)}\`.`,
    );
  }
  try {
    writeSync(control, `${line}\n`);
  } finally {
    closeSync(control);
  }
}
