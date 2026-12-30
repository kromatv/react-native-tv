import { resolve } from 'node:path';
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
import { windowsPackageSteps, windowsRuntimeSteps } from './package-steps.ts';
import { loadWindowsProject } from './windows-project.ts';

const RUNTIME_OPTIONS = { ...PROJECT_OPTIONS, ...COMMON_OPTIONS };
const PACKAGE_OPTIONS = { ...RUNTIME_OPTIONS, ...ENTRY_OPTIONS };

/** `rn-windows build-runtime`: compiles the app's executable. */
export const buildRuntimeCommand: Command = {
  name: 'build-runtime',
  summary: "Compile the runtime against the app's react-native and Expo",
  options: RUNTIME_OPTIONS,
  examples: ['rn-windows build-runtime'],
  async run(args, context) {
    const flags = parseCommandArgs('build-runtime', args, RUNTIME_OPTIONS);
    const reporter = new Reporter({ verbose: flags.verbose ?? false });
    const app = loadWindowsProject(resolve(context.cwd, flags.project ?? '.'));
    const { runtime } = await windowsRuntimeSteps(reporter, app);
    reporter.field('Runtime', runtime);
  },
};

/** `rn-windows package`: builds the app into one program that installs it. */
export const packageCommand: Command = {
  name: 'package',
  summary: 'Build an installer of the app, native runtime and video player included',
  options: PACKAGE_OPTIONS,
  examples: ['rn-windows package', 'rn-windows package --project ./my-app'],
  async run(args, context) {
    const flags = parseCommandArgs('package', args, PACKAGE_OPTIONS);
    const reporter = new Reporter({ verbose: flags.verbose ?? false });
    const root = resolve(context.cwd, flags.project ?? '.');
    const app = loadWindowsProject(root, entryPath(flags, context));
    const [installer = '', msi] = await windowsPackageSteps(reporter, app);
    reporter.line();
    reporter.field('App', formatPath(installer, context.cwd));
    if (msi !== undefined) reporter.field('Package', formatPath(msi, context.cwd));
    reporter.note(
      'Open it on a computer with Windows 10 or 11: it installs the app and starts it.',
    );
  },
};
