import { resolve } from 'node:path';
import { loadAppProject } from '../src/app/app-project.ts';
import { Reporter } from '../src/cli/reporter.ts';
import { buildSimulatorRuntime } from '../src/simulator/simulator-runtime.ts';

const app = loadAppProject(resolve(process.argv[2] ?? 'example'));
const reporter = new Reporter({ verbose: true });
await reporter.step(
  'Simulator runtime',
  (task) => buildSimulatorRuntime(task, app, () => undefined),
  (key) => `${process.platform} ${process.arch}, ${key}`,
);
