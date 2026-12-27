import { createHash } from 'node:crypto';
import { homedir } from 'node:os';
import nodePath, { join } from 'node:path';
import { thisSystem, type SimulatorSystem } from './system.ts';

const LAUNCHER = 'rn-tizen-simulator';
const LIBRARY_EXTENSIONS: Partial<Record<NodeJS.Platform, string>> = {
  darwin: 'dylib',
  win32: 'dll',
};

/** The files and directories of one instance. */
export interface InstanceFiles {
  readonly dir: string;
  /** The app's bundle, apart from those other instances of the same app make. */
  readonly bundle: string;
  /** The staged app: a TV package's `res` directory. */
  readonly app: string;
  readonly appData: string;
  readonly appCache: string;
  readonly log: string;
  readonly pid: string;
  /** The FIFO, or Windows' named pipe, the running app reads commands from. */
  readonly control: string;
  /** Holds the key of the runtime the staged app runs on. */
  readonly runtime: string;
}

/** Where the simulator keeps its builds and instances; `RN_TIZEN_SIMULATOR_HOME` overrides it. */
export function simulatorHome(env: NodeJS.ProcessEnv = process.env): string {
  return env['RN_TIZEN_SIMULATOR_HOME'] ?? join(homedir(), 'rn-tizen-simulator');
}

export function instancesDir(): string {
  return join(simulatorHome(), 'instances');
}

// Windows keeps every named pipe in one flat list of its own.
function controlIn(dir: string): string {
  if (process.platform !== 'win32') return join(dir, 'control');
  const id = createHash('sha256').update(dir).digest('hex').slice(0, 16);
  return String.raw`\\.\pipe\rn-tizen-simulator-` + id;
}

/** The files of the instance called `name`. */
export function instanceFiles(name: string): InstanceFiles {
  const dir = join(instancesDir(), name);
  return {
    dir,
    bundle: join(dir, 'bundle'),
    app: join(dir, 'app'),
    appData: join(dir, 'data'),
    appCache: join(dir, 'cache'),
    log: join(dir, 'app.log'),
    pid: join(dir, 'app.pid'),
    control: controlIn(dir),
    runtime: join(dir, 'runtime'),
  };
}

/**
 * `path` as the runtime takes it, written the way a TV writes one: on Windows,
 * from the root of the drive the app starts on.
 */
export function runtimePath(path: string, { parse, sep } = nodePath): string {
  return `/${path.slice(parse(path).root.length).replaceAll(sep, '/')}`;
}

export function buildsDir(): string {
  return join(simulatorHome(), 'build');
}

export function runtimesDir(): string {
  return join(buildsDir(), 'runtimes');
}

/** The build of the runtime `key` names, there or not. */
export function runtimeDir(key: string): string {
  return join(runtimesDir(), key);
}

/** What the runtime build in `dir` runs an app with: the launcher and the libraries beside it. */
export function appBinariesIn(dir: string): string {
  return join(dir, 'app');
}

/** The licence texts of the libraries the runtime build in `dir` carries. */
export function licensesIn(dir: string): string {
  return join(dir, 'licenses');
}

/** The executable of the runtime build in `dir`, which runs on `system`. */
export function launcherIn(dir: string, system: SimulatorSystem = thisSystem()): string {
  return join(appBinariesIn(dir), system.platform === 'win32' ? `${LAUNCHER}.exe` : LAUNCHER);
}

/** The library with the runtime itself, in the runtime build in `dir`. */
export function runtimeLibraryIn(dir: string): string {
  const extension = LIBRARY_EXTENSIONS[process.platform] ?? 'so';
  return join(appBinariesIn(dir), `libreact-native-tizen.${extension}`);
}
