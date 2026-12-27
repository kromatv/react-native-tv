import type { Reporter } from '../cli/reporter.ts';
import { simulatorInstance, type SimulatorInstance } from '../simulator/instance.ts';
import {
  describeApp,
  describeRuntime,
  readSimulatorStatus,
  type InstanceStatus,
  type RuntimeStatus,
} from '../simulator/simulator-status.ts';

function printInstance(
  reporter: Reporter,
  instance: SimulatorInstance,
  status: InstanceStatus | undefined,
  current: boolean,
): void {
  reporter.line();
  const marker = current ? `  ${reporter.paint('gray', '(this one)')}` : '';
  reporter.field('Instance', `${instance.name}${marker}`);
  reporter.field('App', describeApp(instance.name, status));
  if (status?.runtime) reporter.field('Runtime', status.runtime);
  reporter.field('Log port', `${instance.logPort}`);
}

function describeRuntimes(runtimes: readonly RuntimeStatus[]): string {
  if (runtimes.length === 0) return 'none built: rn-tizen simulator build';
  return runtimes.map(describeRuntime).join(', ');
}

/** `rn-tizen simulator status`: the runtime builds, then `current` and every other instance. */
export function printSimulatorStatus(reporter: Reporter, current: SimulatorInstance): void {
  const status = readSimulatorStatus();
  reporter.field('Runtimes', describeRuntimes(status.runtimes));
  const own = status.instances.find((entry) => entry.name === current.name);
  printInstance(reporter, current, own, true);
  for (const other of status.instances) {
    if (other !== own) printInstance(reporter, simulatorInstance(other.name), other, false);
  }
}
