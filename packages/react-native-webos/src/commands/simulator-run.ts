import { existsSync } from 'node:fs';
import { dirname, join, relative, resolve } from 'node:path';
import { loadAppProject, type AppProject } from '../app/app-project.ts';
import { entryPath, type CommandContext } from '../cli/command.ts';
import { parseLevel, untilInterrupted } from '../cli/log-level-option.ts';
import { parsePort } from '../cli/log-options.ts';
import { FixableError } from '../errors.ts';
import { Reporter } from '../cli/reporter.ts';
import { LogPrinter } from '../logs/log-printer.ts';
import { listenForLogs, type LogServer } from '../logs/log-server.ts';
import { bundleStep, appSetupSteps } from '../pipeline/package-steps.ts';
import { devServerBundleStep } from '../package/dev-server-bundle.ts';
import { simulatorCommandLine, type SimulatorInstance } from '../simulator/instance.ts';
import { launchParams } from '../simulator/launch-params.ts';
import { instanceFiles } from '../simulator/paths.ts';
import {
  compileSimulatorRuntime,
  packSimulatorRuntime,
  readySimulatorRuntime,
  unpackSimulatorRuntime,
  type RuntimeOrigin,
} from '../simulator/prebuilt-runtime.ts';
import { screenSize } from '../simulator/screen-size.ts';
import { requireToRun } from '../simulator/requirements.ts';
import { startApp, stopApp } from '../simulator/start-app.ts';
import { chooseSystem, platformLabel, thisSystem } from '../simulator/system.ts';
import { ensureCaBundle } from '../runtime/ca-bundle.ts';
import { ensureIcuData } from '../runtime/icu-data.ts';
import { stageApp, type SimulatorBundle } from '../simulator/stage-app.ts';
import { tvEnvironment } from '../simulator/tv-profile.ts';
import { showWindow } from '../simulator/window.ts';

/** The flags `rn-webos simulator run` and `build` read. */
export interface SimulatorRunFlags {
  readonly project?: string;
  readonly entry?: string;
  readonly bundle?: string;
  readonly runtime?: string;
  readonly gui?: boolean;
  readonly 'no-logs'?: boolean;
  readonly params?: string;
  readonly screen?: string;
  readonly tv?: string;
  readonly 'log-port'?: string;
  readonly 'dev-server'?: string;
  readonly level?: string;
}

const THIS_COMPUTER = '127.0.0.1';

const ORIGIN_SUMMARY: Readonly<Record<RuntimeOrigin, string>> = {
  built: '',
  downloaded: ', downloaded',
  installed: ', downloaded before',
  unpacked: ', from its archive',
};

/** An app, and the key of the simulator runtime built for its native libraries. */
export interface PreparedApp {
  readonly app: AppProject;
  readonly runtime: string;
}

function openApp(
  reporter: Reporter,
  flags: SimulatorRunFlags,
  context: CommandContext,
): AppProject {
  const app = loadAppProject(resolve(context.cwd, flags.project ?? '.'), entryPath(flags, context));
  const where = relative(context.cwd, app.root);
  const location = where === '' ? '' : `  ${reporter.paint('gray', where)}`;
  reporter.field('App', `${app.config.packageId} ${app.config.version}${location}`);
  return app;
}

function waitNote(reporter: Reporter): () => void {
  return () => reporter.note('Another simulator build is running: waiting for it to finish.');
}

/**
 * Opens the app and makes the simulator and its runtime ready for it: the
 * runtime `ready` finds or compiles.
 */
export async function prepareSimulator(
  reporter: Reporter,
  flags: SimulatorRunFlags,
  context: CommandContext,
  ready: typeof readySimulatorRuntime = readySimulatorRuntime,
): Promise<PreparedApp> {
  const app = openApp(reporter, flags, context);
  if (flags.bundle === undefined) await appSetupSteps(reporter, app);
  const runtime = await reporter.step(
    'Simulator runtime',
    async (task) => {
      await requireToRun(task);
      return ready(task, app, waitNote(reporter));
    },
    ({ key, origin }) =>
      `${process.arch} ${platformLabel(thisSystem())}, ${key}${ORIGIN_SUMMARY[origin]}`,
  );
  return { app, runtime: runtime.key };
}

/** `rn-webos simulator build`: compiles the runtime the app runs on, whatever is published for it. */
export async function buildForSimulator(
  reporter: Reporter,
  flags: SimulatorRunFlags,
  context: CommandContext,
): Promise<void> {
  await prepareSimulator(reporter, flags, context, compileSimulatorRuntime);
}

/** `rn-webos simulator pack`: compiles that runtime and writes the archive other computers download. */
export async function packForSimulator(
  reporter: Reporter,
  flags: SimulatorRunFlags & { readonly out?: string; readonly for?: string },
  context: CommandContext,
): Promise<void> {
  const system = chooseSystem(flags.for);
  const dir = resolve(context.cwd, flags.out ?? '.');
  const app = openApp(reporter, flags, context);
  await reporter.step(
    'Runtime archive',
    (task) => packSimulatorRuntime(task, app, { dir, system }, waitNote(reporter)),
    (archive) => archive ?? 'published already',
  );
}

function runtimeFor({ runtime }: SimulatorRunFlags, { cwd }: CommandContext) {
  if (runtime === undefined) return readySimulatorRuntime;
  return (...[task, app]: Parameters<typeof readySimulatorRuntime>) =>
    unpackSimulatorRuntime(task, app, resolve(cwd, runtime));
}

function givenBytecode(path: string): SimulatorBundle {
  if (existsSync(path)) return { bytecode: path, assetsDir: join(dirname(path), 'assets') };
  throw new FixableError(
    `The bytecode ${path} does not exist`,
    'Pass --bundle the .hbc that `rn-webos bundle` wrote, or leave it out to bundle the app.',
  );
}

function listenForInstanceLogs(
  instance: SimulatorInstance,
  port: number,
  printer: LogPrinter,
): Promise<LogServer> {
  const busy = `Another \`${simulatorCommandLine('run', instance.name)}\` is probably printing its logs: stop it, pass --no-logs, or pass --log-port <port>.`;
  return listenForLogs(port, printer, { inUseHint: busy });
}

async function simulatorBundle(
  reporter: Reporter,
  flags: SimulatorRunFlags,
  app: AppProject,
  context: CommandContext,
  instance: SimulatorInstance,
): Promise<SimulatorBundle> {
  const devServer = flags['dev-server'];
  const outDir = instanceFiles(instance.name).bundle;
  if (devServer !== undefined) {
    return devServerBundleStep(reporter, app, outDir, devServer, () =>
      Promise.resolve(THIS_COMPUTER),
    );
  }
  if (flags.bundle !== undefined) return givenBytecode(resolve(context.cwd, flags.bundle));
  return bundleStep(reporter, app, outDir);
}

/**
 * `rn-webos simulator run`: builds what changed, bundles the app, starts it on
 * the virtual TV of `instance` and prints its logs until Ctrl+C. The app keeps
 * running after that, for `key`, `screenshot`, `view` and `perf`; no other
 * instance is touched.
 */
export async function runInSimulator(
  reporter: Reporter,
  flags: SimulatorRunFlags,
  context: CommandContext,
  instance: SimulatorInstance,
): Promise<void> {
  const tv = tvEnvironment(flags.tv);
  const minimum = parseLevel(flags.level, 'simulator');
  const printer = new LogPrinter({ paint: reporter.paint, minimum, held: true });
  const port = parsePort(flags['log-port'], '--log-port', 'simulator', instance.logPort);
  const server: LogServer | null =
    flags['no-logs'] === true ? null : await listenForInstanceLogs(instance, port, printer);
  try {
    reporter.field('Instance', instance.name);
    const { app, runtime } = await prepareSimulator(
      reporter,
      flags,
      context,
      runtimeFor(flags, context),
    );
    const bundle: SimulatorBundle = await simulatorBundle(reporter, flags, app, context, instance);
    await reporter.step(
      'Start',
      async (task) => {
        const log = { host: THIS_COMPUTER, port: server?.port ?? port };
        const icuData = await ensureIcuData(task, app.config.locales);
        const caBundle = await ensureCaBundle(task);
        // Windows replaces no file a running app has open.
        await stopApp(instance);
        await stageApp(instance, app, bundle, log, { key: runtime, icuData, caBundle });
        return startApp(instance, {
          launchParams: launchParams(flags.params),
          screen: screenSize(flags.screen),
          tv,
        });
      },
      (pid) => `pid ${pid}`,
    );
    if (flags.gui === true) showWindow(instance);
    if (server === null) return;
    reporter.line();
    reporter.note('Logs from the simulator. Ctrl+C stops printing them; the app keeps running.');
    printer.release();
    await untilInterrupted();
  } finally {
    await server?.close();
  }
}
