import { spawn } from 'node:child_process';
import { once } from 'node:events';
import { join, resolve } from 'node:path';
import {
  COMMON_OPTIONS,
  ENTRY_OPTIONS,
  entryPath,
  parseCommandArgs,
  PROJECT_OPTIONS,
  type Command,
} from '../cli/command.ts';
import { formatPath } from '../cli/format.ts';
import { Reporter } from '../cli/reporter.ts';
import { computerRuntimeSteps } from '../computer/computer-runtime.ts';
import { loadLinuxProject } from './linux-project.ts';
import { linuxAppSteps, linuxPackageSteps } from './package-steps.ts';

const RUNTIME_OPTIONS = { ...PROJECT_OPTIONS, ...COMMON_OPTIONS };
const PACKAGE_OPTIONS = { ...RUNTIME_OPTIONS, ...ENTRY_OPTIONS };

/** `rn-linux build-runtime`: compiles the runtime for a Linux computer. */
export const buildRuntimeCommand: Command = {
  name: 'build-runtime',
  summary: "Compile the runtime against the app's react-native and Expo",
  options: RUNTIME_OPTIONS,
  examples: ['rn-linux build-runtime'],
  async run(args, context) {
    const flags = parseCommandArgs('build-runtime', args, RUNTIME_OPTIONS);
    const reporter = new Reporter({ verbose: flags.verbose ?? false });
    const app = loadLinuxProject(resolve(context.cwd, flags.project ?? '.'));
    reporter.field('Runtime', await computerRuntimeSteps(reporter, app, { target: 'linux' }));
  },
};

/** `rn-linux package`: builds the app into one file a Linux computer runs. */
export const packageCommand: Command = {
  name: 'package',
  summary: 'Build an AppImage of the app, native runtime and video player included',
  options: PACKAGE_OPTIONS,
  examples: ['rn-linux package', 'rn-linux package --project ./my-app'],
  async run(args, context) {
    const flags = parseCommandArgs('package', args, PACKAGE_OPTIONS);
    const reporter = new Reporter({ verbose: flags.verbose ?? false });
    const root = resolve(context.cwd, flags.project ?? '.');
    const file = await linuxPackageSteps(
      reporter,
      loadLinuxProject(root, entryPath(flags, context)),
    );
    reporter.line();
    reporter.field('App', formatPath(file, context.cwd));
    reporter.note('Run it, or install it for this user with --install.');
  },
};

/** `rn-linux run`: builds the app and starts it on this computer. */
export const runCommand: Command = {
  name: 'run',
  summary: 'Build the app and start it on this computer',
  options: PACKAGE_OPTIONS,
  examples: ['rn-linux run'],
  async run(args, context) {
    const flags = parseCommandArgs('run', args, PACKAGE_OPTIONS);
    const reporter = new Reporter({ verbose: flags.verbose ?? false });
    const root = resolve(context.cwd, flags.project ?? '.');
    const appDir = await linuxAppSteps(reporter, loadLinuxProject(root, entryPath(flags, context)));
    const app = spawn(join(appDir, 'AppRun'), { stdio: 'inherit' });
    const [code] = await once(app, 'close');
    if (code !== 0) throw new Error(`The app ended with code ${code}`);
  },
};
