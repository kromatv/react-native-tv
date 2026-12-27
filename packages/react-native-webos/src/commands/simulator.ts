import { join, resolve } from 'node:path';
import { z } from 'zod';
import { cacheDir } from '../cache-dir.ts';
import {
  COMMON_OPTIONS,
  ENTRY_OPTIONS,
  parseCommandArgs,
  PROJECT_OPTIONS,
  UsageError,
  type Command,
  type CommandContext,
  type OptionSpecs,
} from '../cli/command.ts';
import { LEVEL_OPTIONS } from '../cli/log-level-option.ts';
import { parsePort } from '../cli/log-options.ts';
import { Reporter } from '../cli/reporter.ts';
import { closestMatch } from '../cli/suggest.ts';
import { parsePerfFlags, PERF_OPTIONS } from '../perf/perf-options.ts';
import { watchPerf } from '../perf/watch-perf.ts';
import { splitActionArgs } from '../simulator/action-args.ts';
import {
  chooseInstance,
  DEFAULT_INSTANCE,
  INSTANCE_ENV,
  simulatorCommandLine,
  type SimulatorInstance,
} from '../simulator/instance.ts';
import { launchParams } from '../simulator/launch-params.ts';
import { SCREEN_SIZES, screenSize } from '../simulator/screen-size.ts';
import { crashReport, printLog } from '../simulator/app-log.ts';
import { requireSupportedSystem } from '../simulator/requirements.ts';
import {
  openUrl,
  pressKeys,
  pushFile,
  saveScreenshot,
  sendControl,
  sendLifecycle,
  sendPointer,
  type PointerCommand,
} from '../simulator/simulator.ts';
import { cleanSimulatorRuntimes } from '../simulator/simulator-runtime.ts';
import { startApp, stopApp } from '../simulator/start-app.ts';
import { TV_MODEL_YEARS, tvEnvironment } from '../simulator/tv-profile.ts';
import { showWindow } from '../simulator/window.ts';
import { buildForSimulator, packForSimulator, runInSimulator } from './simulator-run.ts';
import { printSimulatorStatus } from './simulator-status.ts';

const DEFAULT_LOG_LINES = 200;
const MAX_LOG_LINES = 100_000;

const lineCountSchema = z.coerce.number().int().nonnegative().max(MAX_LOG_LINES);
const coordinateSchema = z.coerce.number().int().min(0).max(8192);
const pointSchema = z.tuple([coordinateSchema, coordinateSchema]);
const wheelSchema = z.coerce.number().min(-100).max(100);

const OPTIONS = {
  instance: {
    type: 'string',
    placeholder: '<name>',
    description: `The instance to act on, each with its own screen, app and log port (default: $${INSTANCE_ENV}, else ${DEFAULT_INSTANCE})`,
  },
  bundle: {
    type: 'string',
    placeholder: '<file.hbc>',
    description: 'run: start this Hermes bytecode instead of bundling the app',
  },
  runtime: {
    type: 'string',
    placeholder: '<archive>',
    description:
      'run: run on the runtime in this archive, which `pack` wrote, instead of downloading or compiling one',
  },
  'dev-server': {
    type: 'string',
    placeholder: '<origin>',
    description:
      'run: load the bundle from this `expo start` dev server instead of bundling the app: Fast Refresh, r to reload, LogBox and logs in its terminal',
  },
  gui: { type: 'boolean', description: 'run: also show the screen in a window' },
  params: {
    type: 'string',
    placeholder: '<json>',
    description:
      'run, restart, relaunch: the parameters the app is launched with, as a TV passes them: \'{"contentTarget":"myapp://item/42"}\'',
  },
  screen: {
    type: 'string',
    placeholder: '<size>',
    description: `run, restart: the screen the app gets, ${SCREEN_SIZES[0]} as on a UHD TV or ${SCREEN_SIZES[1]} as on a Full HD TV (default: the instance's last, else ${SCREEN_SIZES[0]})`,
  },
  tv: {
    type: 'string',
    placeholder: '<year>',
    description: `run, restart: behave as an LG TV of this model year, from ${TV_MODEL_YEARS.at(0)} to ${TV_MODEL_YEARS.at(-1)}: a TV's speed, its webOS version and codecs (default: a recent TV at this computer's speed)`,
  },
  'no-logs': {
    type: 'boolean',
    description: 'run: exit once the app is up instead of printing its logs',
  },
  'log-port': {
    type: 'string',
    placeholder: '<port>',
    description:
      "run, perf: the port on this computer the app streams its logs to (default: the instance's own, see status)",
  },
  ...LEVEL_OPTIONS,
  ...PERF_OPTIONS,
  out: {
    type: 'string',
    placeholder: '<file>',
    description:
      'screenshot: where to save the PNG (default: simulator/<instance>/screenshot.png in the cache); perf: where to save the samples; pack: the directory for the archive (default: this one)',
  },
  for: {
    type: 'string',
    placeholder: '<system>',
    description:
      'pack: the system the archive runs on, windows-x64 or windows-arm64 (default: this one)',
  },
  follow: { type: 'boolean', short: 'f', description: 'logs: keep printing until Ctrl+C' },
  lines: {
    type: 'string',
    short: 'n',
    placeholder: '<count>',
    description: `logs: how many lines to print first (default: ${DEFAULT_LOG_LINES})`,
  },
  ...PROJECT_OPTIONS,
  ...ENTRY_OPTIONS,
  ...COMMON_OPTIONS,
} as const satisfies OptionSpecs;

type Flags = ReturnType<typeof parseCommandArgs<typeof OPTIONS>>;

interface Invocation {
  readonly positionals: readonly string[];
  readonly flags: Flags;
  readonly instance: SimulatorInstance;
  readonly reporter: Reporter;
  readonly context: CommandContext;
}

type Action = (invocation: Invocation) => Promise<void>;

function lineCount(value: string | undefined): number {
  if (value === undefined) return DEFAULT_LOG_LINES;
  const parsed = lineCountSchema.safeParse(value);
  if (parsed.success) return parsed.data;
  throw new UsageError(`--lines must be a whole number of lines, got ${value}`, 'simulator');
}

function pointerMove(words: readonly string[]): { type: 'move'; x: number; y: number } {
  const parsed = pointSchema.safeParse(words);
  if (parsed.success) return { type: 'move', x: parsed.data[0], y: parsed.data[1] };
  throw new UsageError(
    `The pointer takes x and y in screen pixels, got ${words.join(' ')}`,
    'simulator',
  );
}

function requirePositionals(invocation: Invocation, what: string): readonly string[] {
  if (invocation.positionals.length > 0) return invocation.positionals;
  throw new UsageError(`simulator needs ${what}`, 'simulator');
}

async function step(
  reporter: Reporter,
  title: string,
  work: () => void | Promise<void>,
  summary = '',
): Promise<void> {
  await reporter.step(
    title,
    async () => work(),
    () => summary,
  );
}

const ACTIONS: Readonly<Record<string, Action>> = {
  run: ({ flags, reporter, context, instance }) =>
    runInSimulator(reporter, flags, context, instance),
  build: ({ flags, reporter, context }) => buildForSimulator(reporter, flags, context),
  pack: ({ flags, reporter, context }) => packForSimulator(reporter, flags, context),
  view: async ({ reporter, instance }) => {
    await step(reporter, 'Window', () => showWindow(instance), instance.name);
    reporter.note('Arrows, Enter and Esc work as the remote while the window has the focus.');
  },
  screenshot: async ({ flags, reporter, instance }) => {
    const path = flags.out ?? join(cacheDir(), 'simulator', instance.name, 'screenshot.png');
    await reporter.step(
      'Screenshot',
      () => saveScreenshot(instance, path),
      (saved) => saved,
    );
  },
  key: (invocation) => {
    const keys = requirePositionals(invocation, 'the keys to press, e.g. `key Down Enter`');
    return step(
      invocation.reporter,
      'Keys',
      () => pressKeys(invocation.instance, keys),
      keys.join(' '),
    );
  },
  push: (invocation) => {
    const [source = '', path = ''] = requirePositionals(
      invocation,
      "a file and its path in the app's data, e.g. `push session.json my-app/session.json`",
    );
    if (path === '') throw new UsageError('push takes a file and where it goes', 'simulator');
    return step(
      invocation.reporter,
      'Push',
      () => pushFile(invocation.instance, resolve(invocation.context.cwd, source), path),
      path,
    );
  },
  pause: ({ reporter, instance }) =>
    step(reporter, 'Pause', () => sendLifecycle(instance, 'pause')),
  resume: ({ reporter, instance }) =>
    step(reporter, 'Resume', () => sendLifecycle(instance, 'resume')),
  'open-url': (invocation) => {
    const [url = ''] = requirePositionals(invocation, 'a URL, e.g. `open-url myapp://item/42`');
    return step(invocation.reporter, 'Deep link', () => openUrl(invocation.instance, url), url);
  },
  relaunch: ({ flags, reporter, instance }) => {
    const params = launchParams(flags.params) ?? '{}';
    return step(reporter, 'Relaunch', () => sendControl(instance, 'relaunch', [params]), params);
  },
  text: (invocation) => {
    const text = requirePositionals(
      invocation,
      'the text the on-screen keyboard types, e.g. `text "Blade Runner"`',
    ).join(' ');
    return step(
      invocation.reporter,
      'Text',
      () => sendControl(invocation.instance, 'text', [text]),
      text,
    );
  },
  pointer: (invocation) => {
    const words = requirePositionals(
      invocation,
      'where the pointer goes, in screen pixels, e.g. `pointer 960 540`',
    );
    const move = pointerMove(words);
    return step(
      invocation.reporter,
      'Pointer',
      () => sendPointer(invocation.instance, [move]),
      `${move.x}, ${move.y}`,
    );
  },
  click: (invocation) => {
    const move = invocation.positionals.length > 0 ? [pointerMove(invocation.positionals)] : [];
    const commands: PointerCommand[] = [...move, { type: 'down' }, { type: 'up' }];
    return step(invocation.reporter, 'Click', () => sendPointer(invocation.instance, commands));
  },
  wheel: (invocation) => {
    const [notches = ''] = requirePositionals(
      invocation,
      'how far the wheel turns, e.g. `wheel -3` to scroll down three notches',
    );
    const parsed = wheelSchema.safeParse(notches);
    if (!parsed.success) {
      throw new UsageError(`wheel takes a number of notches, got ${notches}`, 'simulator');
    }
    return step(
      invocation.reporter,
      'Wheel',
      () => sendPointer(invocation.instance, [{ type: 'wheel', notches: parsed.data }]),
      notches,
    );
  },
  perf: ({ flags, reporter, instance, context }) =>
    watchPerf(reporter, {
      ...parsePerfFlags(flags, 'simulator', context.cwd),
      port: parsePort(flags['log-port'], '--log-port', 'simulator', instance.logPort),
      device: null,
      app: null,
      inUseHint: `Another \`${simulatorCommandLine('run', instance.name)}\` is printing its logs: stop it, or start the app with --no-logs.`,
    }).then(() => undefined),
  restart: async ({ flags, reporter, instance }) => {
    await reporter.step(
      'Restart',
      () =>
        startApp(instance, {
          launchParams: launchParams(flags.params),
          screen: screenSize(flags.screen),
          tv: tvEnvironment(flags.tv),
        }),
      (pid) => `pid ${pid}`,
    );
  },
  logs: async ({ flags, instance }) => {
    const lines = lineCount(flags.lines);
    await printLog(instance, { lines, follow: flags.follow === true });
  },
  crash: async ({ reporter, instance }) => {
    reporter.line(crashReport(instance));
  },
  status: async ({ reporter, instance }) => printSimulatorStatus(reporter, instance),
  stop: ({ reporter, instance }) => step(reporter, 'Stop', () => stopApp(instance), instance.name),
  clean: async ({ reporter }) => {
    await reporter.step(
      'Clean',
      () => Promise.resolve(cleanSimulatorRuntimes()),
      (removed) =>
        removed.length === 0 ? 'every runtime build is in use' : `removed ${removed.join(', ')}`,
    );
  },
};

function findAction(name: string | undefined): Action {
  if (name === undefined) {
    throw new UsageError('simulator needs an action, e.g. `rn-webos simulator run`', 'simulator');
  }
  const action = ACTIONS[name];
  if (action !== undefined) return action;
  const suggestion = closestMatch(name, Object.keys(ACTIONS));
  const hint = suggestion === null ? '' : `. Did you mean ${suggestion}?`;
  throw new UsageError(`Unknown simulator action ${name}${hint}`, 'simulator');
}

/** `rn-webos simulator`: runs and drives the app on a virtual TV. */
export const simulatorCommand: Command = {
  name: 'simulator',
  summary: 'Run the app on a virtual TV on this computer, headless or in a window, and drive it',
  options: OPTIONS,
  examples: [
    'rn-webos simulator run                  build, bundle and start the app, then print its logs',
    'rn-webos simulator run --gui            the same, and show the screen in a window',
    'rn-webos simulator run --dev-server http://localhost:8081  load the bundle from `expo start`, with Fast Refresh',
    'rn-webos simulator view                 show the screen of the running app in a window',
    'rn-webos simulator screenshot --out shot.png',
    'rn-webos simulator key Down Down Enter  Up Down Left Right Enter Back Play Pause Stop Red ...',
    'rn-webos simulator key Enter:800        hold a key for 800 ms',
    'rn-webos simulator text "Blade Runner"  type into the focused text field, as the on-screen keyboard does',
    "rn-webos simulator pointer 960 540      move the remote's pointer; click presses its button, wheel -3 scrolls",
    "rn-webos simulator push session.json my-app/session.json  copy a file into the app's data",
    'rn-webos simulator pause                send the app to the background; resume brings it back',
    'rn-webos simulator open-url myapp://item/42',
    `rn-webos simulator relaunch --params '{"contentTarget":"myapp://item/42"}'  launch the running app again, as the TV does`,
    'rn-webos simulator restart              start the app again, without rebuilding',
    'rn-webos simulator build                rebuild the native runtime only',
    'rn-webos simulator pack --out dist      the runtime as an archive, for other computers to download',
    'rn-webos simulator pack --for windows-x64 --out dist  the same for a Windows computer, compiled here',
    'rn-webos simulator clean                remove the runtime builds no instance runs',
    'rn-webos simulator logs -f',
    'rn-webos simulator crash                backtrace of the last native crash',
    'rn-webos simulator perf --duration 20   frame times, thread load and heap, every second',
    'rn-webos simulator status               the runtime builds and every instance',
    'rn-webos simulator stop                 stop the app; other instances keep running',
    'rn-webos simulator run --instance ui-a  a second app on its own screen, beside the default one',
  ],
  async run(args, context) {
    const [name, ...rest] = args;
    const action = findAction(name);
    const { positionals, options } = splitActionArgs(rest, OPTIONS);
    const flags = parseCommandArgs('simulator', options, OPTIONS);
    const instance = chooseInstance(flags.instance, process.env);
    requireSupportedSystem();
    const reporter = new Reporter({ verbose: flags.verbose ?? false });
    await action({ positionals, flags, instance, reporter, context });
  },
};
