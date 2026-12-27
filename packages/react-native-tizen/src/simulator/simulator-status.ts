import { existsSync } from 'node:fs';
import { join } from 'node:path';
import { RUNTIME_CONFIG_FILE } from '../package/runtime-config.ts';
import { lastCrash } from './app-log.ts';
import { simulatorCommandLine, simulatorInstance } from './instance.ts';
import { instanceFiles } from './paths.ts';
import { lastPid, runningPid } from './running-app.ts';
import { instanceNames, isRuntimeBuilt, runtimeKeys, stagedRuntime } from './runtimes.ts';

/** What runs in one simulator instance. */
export interface InstanceStatus {
  readonly name: string;
  readonly staged: boolean;
  /** The running app's process id. */
  readonly app: number | null;
  readonly lastApp: number | null;
  readonly crashed: boolean;
  /** The key of the runtime it runs. */
  readonly runtime: string | null;
}

/** One runtime build. */
export interface RuntimeStatus {
  readonly key: string;
  readonly built: boolean;
}

/** Every runtime build and every instance. */
export interface SimulatorStatus {
  readonly runtimes: readonly RuntimeStatus[];
  readonly instances: readonly InstanceStatus[];
}

function instanceStatus(name: string): InstanceStatus {
  const instance = simulatorInstance(name);
  const files = instanceFiles(name);
  const app = runningPid(instance);
  return {
    name,
    staged: existsSync(join(files.app, RUNTIME_CONFIG_FILE)),
    app,
    lastApp: lastPid(instance),
    crashed: app === null && lastCrash(instance) !== null,
    runtime: stagedRuntime(files),
  };
}

export function readSimulatorStatus(): SimulatorStatus {
  return {
    runtimes: runtimeKeys().map((key) => ({ key, built: isRuntimeBuilt(key) })),
    instances: instanceNames().map(instanceStatus),
  };
}

/** One line about the app in instance `name`: running, crashed, stopped or never started. */
export function describeApp(name: string, status: InstanceStatus | undefined): string {
  if (status !== undefined && status.app !== null) return `running (pid ${status.app})`;
  if (status?.crashed === true) {
    return `crashed (pid ${status.lastApp}): ${simulatorCommandLine('crash', name)}`;
  }
  if (status?.staged === true) return `stopped: ${simulatorCommandLine('restart', name)}`;
  return `not started: ${simulatorCommandLine('run', name)}`;
}

/** One line about a runtime build: its key, and whether it is built. */
export function describeRuntime({ key, built }: RuntimeStatus): string {
  return built ? key : `${key}, not built`;
}
