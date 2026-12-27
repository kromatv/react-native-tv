import { closeSync, constants, openSync, readFileSync, writeSync } from 'node:fs';
import { FixableError } from '../errors.ts';
import { simulatorCommandLine, type SimulatorInstance } from './instance.ts';
import { instanceFiles } from './paths.ts';

/** Opens the control FIFO of `instance` to write to; null where no running app reads it. */
function openControl(instance: SimulatorInstance): number | null {
  try {
    return openSync(
      instanceFiles(instance.name).control,
      constants.O_WRONLY | constants.O_NONBLOCK,
    );
  } catch {
    return null;
  }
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
 * reads its control FIFO, so a number another program took since is not one.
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
