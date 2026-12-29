import { installHint } from '../cli/install-hints.ts';
import { findProgram } from '../doctor/find-program.ts';
import { FixableError } from '../errors.ts';
import type { Task } from '../task.ts';
import { thisSystem, type SimulatorSystem } from './system.ts';

const BUILD_PROGRAMS = ['clang', 'cmake', 'ninja', 'python3', 'git'];

// Mesa's llvmpipe stands in for the TV's OpenGL ES driver where there is no
// GPU, and libmpv plays the video.
const RUN_PACKAGES = [
  'libegl1',
  'libgles2',
  'libgl1-mesa-dri',
  'libatomic1',
  'zlib1g',
  'libmpv2',
  'fonts-dejavu-core',
  'fonts-noto-core',
];

/** The packages that compile the runtime on a Debian or Ubuntu computer. */
export const COMPILER_PACKAGES = [
  'clang',
  'lld',
  'llvm',
  'cmake',
  'ninja-build',
  'pkg-config',
  'ccache',
  'git',
  'python3',
  'xz-utils',
];

/** The packages it is compiled against there: SDL's X11 backend, which shows its window, needs the X headers. */
export const LIBRARY_PACKAGES = [
  'libegl-dev',
  'libgles-dev',
  'zlib1g-dev',
  'libicu-dev',
  'libx11-dev',
  'libxext-dev',
  'libxrandr-dev',
  'libxcursor-dev',
  'libxi-dev',
  'libxfixes-dev',
  'libxss-dev',
  'libxtst-dev',
  'libxkbcommon-dev',
];

async function installedPackages(task: Task, names: readonly string[]): Promise<Set<string>> {
  const script = `dpkg-query -W -f '\${Package} \${db:Status-Status}\\n' "$@" 2>/dev/null || true`;
  const output = await task.run(['sh', '-c', script, 'sh', ...names]);
  return new Set(
    output
      .split('\n')
      .filter((line) => line.endsWith(' installed'))
      .map((line) => line.slice(0, line.indexOf(' '))),
  );
}

/**
 * Fails with the command that installs them where a Debian or Ubuntu computer
 * lacks one of the packages `names`, which `owner` needs. Asks nothing elsewhere.
 */
export async function requirePackages(
  task: Task,
  names: readonly string[],
  owner = 'The simulator',
): Promise<void> {
  if (findProgram('dpkg-query') === null) return;
  task.progress('packages');
  const installed = await installedPackages(task, names);
  const missing = names.filter((name) => !installed.has(name));
  if (missing.length === 0) return;
  throw new FixableError(
    `${owner} needs packages this computer does not have`,
    `sudo apt-get install -y --no-install-recommends ${missing.join(' ')}`,
  );
}

/** Fails with what to do where the simulator does not run. */
export function requireSupportedSystem(platform: NodeJS.Platform = process.platform): void {
  if (platform === 'linux' || platform === 'darwin' || platform === 'win32') return;
  throw new FixableError(
    'The simulator runs on macOS, Linux and Windows',
    'Run it on one of them, or in a Linux container.',
  );
}

/** Fails with what to install where this computer lacks what an app's runtime runs with. */
export async function requireToRun(task: Task): Promise<void> {
  if (process.platform === 'linux') await requirePackages(task, RUN_PACKAGES);
}

/** Fails with what to install where this computer lacks what a runtime for `system` is compiled with. */
export async function requireToBuild(
  task: Task,
  system: SimulatorSystem = thisSystem(),
): Promise<void> {
  if (process.platform === 'win32') {
    throw new FixableError(
      'No simulator runtime is published for this app, and Windows does not compile it',
      'On Linux or in WSL, run `rn-webos simulator pack --for windows-x64`, and publish the archive where `simulatorRuntimes` says.',
    );
  }
  if (process.platform === 'linux') {
    const libraries = system.platform === 'linux' ? LIBRARY_PACKAGES : [];
    await requirePackages(task, [...COMPILER_PACKAGES, ...libraries]);
  }
  const missing = BUILD_PROGRAMS.find((program) => findProgram(program) === null);
  if (missing === undefined) return;
  throw new FixableError(
    `The simulator is compiled with ${missing}, which is not here`,
    installHint(missing),
  );
}
