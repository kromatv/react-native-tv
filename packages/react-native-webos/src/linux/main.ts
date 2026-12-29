#!/usr/bin/env node
import { runProgram } from '../cli/run-program.ts';
import { buildRuntimeCommand, packageCommand, runCommand } from './commands.ts';

const PROGRAM = {
  name: 'rn-linux',
  summary: 'build an Expo app into a Linux app for a television or a Steam Deck',
  commands: [runCommand, packageCommand, buildRuntimeCommand],
};

process.exitCode = await runProgram(PROGRAM, process.argv.slice(2), {
  out: process.stdout,
  err: process.stderr,
});
