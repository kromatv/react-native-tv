import { installHint } from '../cli/install-hints.ts';
import { findProgram } from '../doctor/find-program.ts';
import { FixableError } from '../errors.ts';
import type { Task } from '../task.ts';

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

// SDL's X11 backend, which shows the simulator's window, needs the X headers.
const BUILD_PACKAGES = [
  'clang',
  'lld',
  'llvm',
  'cmake',
  'ninja-build',
  'pkg-config',
  'ccache',
  'git',
  'python3',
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

async function requirePackages(task: Task, names: readonly string[]): Promise<void> {
  if (findProgram('dpkg-query') === null) return;
  task.progress('packages');
  const installed = await installedPackages(task, names);
  const missing = names.filter((name) => !installed.has(name));
  if (missing.length === 0) return;
  throw new FixableError(
    'The simulator needs packages this computer does not have',
    `sudo apt-get install -y --no-install-recommends ${missing.join(' ')}`,
  );
}

/** Fails with what to do where the simulator does not run. */
export function requireSupportedSystem(platform: NodeJS.Platform = process.platform): void {
  if (platform === 'linux' || platform === 'darwin') return;
  throw new FixableError(
    'The simulator runs on macOS and Linux',
    'On Windows, run it in WSL: `wsl --install`, then the same command in its terminal.',
  );
}

/** Fails with what to install where this computer lacks what an app's runtime runs with. */
export async function requireToRun(task: Task): Promise<void> {
  if (process.platform === 'linux') await requirePackages(task, RUN_PACKAGES);
}

/** Fails with what to install where this computer lacks what a runtime is compiled with. */
export async function requireToBuild(task: Task): Promise<void> {
  if (process.platform === 'linux') await requirePackages(task, BUILD_PACKAGES);
  const missing = BUILD_PROGRAMS.find((program) => findProgram(program) === null);
  if (missing === undefined) return;
  throw new FixableError(
    `The simulator is compiled with ${missing}, which is not here`,
    installHint(missing),
  );
}
