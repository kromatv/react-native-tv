#!/usr/bin/env node
import { runProgram } from '../cli/run-program.ts';
import { buildRuntimeCommand, packageCommand } from './commands.ts';

const PROGRAM = {
  name: 'rn-windows',
  summary: 'build an Expo app into a Windows app',
  commands: [packageCommand, buildRuntimeCommand],
};

process.exitCode = await runProgram(PROGRAM, process.argv.slice(2), {
  out: process.stdout,
  err: process.stderr,
});
