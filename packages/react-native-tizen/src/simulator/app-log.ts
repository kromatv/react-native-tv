import { closeSync, existsSync, openSync, readFileSync, readSync, statSync } from 'node:fs';
import { untilInterrupted } from '../cli/log-level-option.ts';
import {
  type FrameResolver,
  NATIVE_CRASH_PREFIX,
  symbolizeCrashReport,
} from '../logs/native-crash.ts';
import { llvmFrameResolver } from '../logs/llvm-symbolizer.ts';
import { parseLogLine } from '../logs/log-line.ts';
import { atosFrameResolver } from './atos.ts';
import type { SimulatorInstance } from './instance.ts';
import { instanceFiles, runtimeDir, runtimeLibraryIn } from './paths.ts';
import { stagedRuntime } from './runtimes.ts';

const FOLLOW_MS = 150;

interface LogOptions {
  readonly lines: number;
  readonly follow: boolean;
}

function lastLinesOf(text: string, count: number): string {
  const lines = text.split('\n');
  const ended = lines.at(-1) === '' ? 1 : 0;
  return lines.slice(-(count + ended)).join('\n');
}

function copyFrom(log: string, offset: number): number {
  const { size } = statSync(log);
  const start = size < offset ? 0 : offset;
  if (size === start) return size;
  const added = Buffer.alloc(size - start);
  const file = openSync(log, 'r');
  try {
    readSync(file, added, 0, added.length, start);
  } finally {
    closeSync(file);
  }
  process.stdout.write(added);
  return size;
}

function readLog(instance: SimulatorInstance): string {
  const { log } = instanceFiles(instance.name);
  return existsSync(log) ? readFileSync(log, 'utf8') : '';
}

/** Prints the log of the app in `instance` to this terminal, and follows it until Ctrl+C when asked. */
export async function printLog(instance: SimulatorInstance, options: LogOptions): Promise<void> {
  const { log } = instanceFiles(instance.name);
  const text = readLog(instance);
  if (options.lines > 0) process.stdout.write(lastLinesOf(text, options.lines));
  if (!options.follow) return;
  let offset = Buffer.byteLength(text);
  const timer = setInterval(() => {
    if (existsSync(log)) offset = copyFrom(log, offset);
  }, FOLLOW_MS);
  await untilInterrupted();
  clearInterval(timer);
}

/** The report the last run of the app in `instance` ended with, or null when it did not crash. */
export function lastCrash(instance: SimulatorInstance): string | null {
  const reports = readLog(instance)
    .split('\n')
    .filter((line) => line.includes(NATIVE_CRASH_PREFIX))
    .map((line) => parseLogLine(line).message)
    .filter((message) => message.startsWith(NATIVE_CRASH_PREFIX));
  return reports.at(-1) ?? null;
}

function frameResolver(library: string): FrameResolver | null {
  return process.platform === 'darwin' ? atosFrameResolver(library) : llvmFrameResolver(library);
}

/** The last native crash of the app in `instance`, with the function of each frame where a tool here can name it. */
export function crashReport(instance: SimulatorInstance): string {
  const report = lastCrash(instance);
  if (report === null) return `The app in instance ${instance.name} has not crashed.`;
  const key = stagedRuntime(instanceFiles(instance.name));
  const resolve = key === null ? null : frameResolver(runtimeLibraryIn(runtimeDir(key)));
  return resolve === null ? report : symbolizeCrashReport(report, resolve);
}
