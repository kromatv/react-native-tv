import { buildRuntimeCommand } from '../commands/build-runtime.ts';
import { bundleCommand } from '../commands/bundle.ts';
import { connectCommand } from '../commands/connect.ts';
import { devicesCommand } from '../commands/devices.ts';
import { doctorCommand } from '../commands/doctor.ts';
import { initCommand } from '../commands/init.ts';
import { installCommand } from '../commands/install.ts';
import { keyCommand } from '../commands/key.ts';
import { logsCommand } from '../commands/logs.ts';
import { packageCommand } from '../commands/package.ts';
import { perfCommand } from '../commands/perf.ts';
import { runCommand } from '../commands/run.ts';
import { screenshotCommand } from '../commands/screenshot.ts';
import { setupCommand } from '../commands/setup.ts';
import { simulatorCommand } from '../commands/simulator.ts';
import { uninstallCommand } from '../commands/uninstall.ts';
import type { Program } from './help.ts';
import { runProgram, type CliStreams } from './run-program.ts';

const WEBOS_PROGRAM: Program = {
  name: 'rn-webos',
  summary: 'build an Expo app into an LG webOS TV package, and run it',
  commands: [
    initCommand,
    doctorCommand,
    devicesCommand,
    connectCommand,
    setupCommand,
    buildRuntimeCommand,
    bundleCommand,
    packageCommand,
    runCommand,
    installCommand,
    uninstallCommand,
    logsCommand,
    keyCommand,
    screenshotCommand,
    perfCommand,
    simulatorCommand,
  ],
};

/** Runs `rn-webos` with `argv` and returns its exit code; a failure is printed to `err`. */
export function runCli(argv: readonly string[], streams: CliStreams): Promise<number> {
  return runProgram(WEBOS_PROGRAM, argv, streams);
}
