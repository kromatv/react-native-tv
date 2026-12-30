#!/usr/bin/env node
import { runProgram } from '../cli/run-program.ts';
import { buildRuntimeCommand, packageCommand } from './commands.ts';

const PROGRAM = {
  name: 'rn-macos',
  summary: 'build an Expo app into a Mac app',
  commands: [packageCommand, buildRuntimeCommand],
};

process.exitCode = await runProgram(PROGRAM, process.argv.slice(2), {
  out: process.stdout,
  err: process.stderr,
});
