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
import { loadMacosProject } from './macos-project.ts';
import { macosPackageSteps, macosRuntimeSteps } from './package-steps.ts';

const RUNTIME_OPTIONS = { ...PROJECT_OPTIONS, ...COMMON_OPTIONS };
const PACKAGE_OPTIONS = { ...RUNTIME_OPTIONS, ...ENTRY_OPTIONS };

/** `rn-macos build-runtime`: compiles the app's executable. */
export const buildRuntimeCommand: Command = {
  name: 'build-runtime',
  summary: "Compile the runtime against the app's react-native and Expo",
  options: RUNTIME_OPTIONS,
  examples: ['rn-macos build-runtime'],
  async run(args, context) {
    const flags = parseCommandArgs('build-runtime', args, RUNTIME_OPTIONS);
    const reporter = new Reporter({ verbose: flags.verbose ?? false });
    const app = loadMacosProject(resolve(context.cwd, flags.project ?? '.'));
    reporter.field('Runtime', await macosRuntimeSteps(reporter, app));
  },
};

/** `rn-macos package`: builds the app, and a disk image that holds it. */
export const packageCommand: Command = {
  name: 'package',
  summary: 'Build the app and its disk image, native runtime and video player included',
  options: PACKAGE_OPTIONS,
  examples: ['rn-macos package', 'rn-macos package --project ./my-app'],
  async run(args, context) {
    const flags = parseCommandArgs('package', args, PACKAGE_OPTIONS);
    const reporter = new Reporter({ verbose: flags.verbose ?? false });
    const root = resolve(context.cwd, flags.project ?? '.');
    const app = loadMacosProject(root, entryPath(flags, context));
    const { bundle, diskImage } = await macosPackageSteps(reporter, app);
    reporter.line();
    reporter.field('App', formatPath(bundle, context.cwd));
    reporter.field('Disk image', formatPath(diskImage, context.cwd));
    reporter.note('Sign it before you give it to others: docs/macos.md, Signing.');
  },
};
