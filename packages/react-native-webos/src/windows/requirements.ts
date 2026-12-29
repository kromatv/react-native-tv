import { FixableError } from '../errors.ts';
import { COMPILER_PACKAGES, requirePackages } from '../simulator/requirements.ts';
import type { Task } from '../task.ts';

const WINDOWS_PACKAGES = [
  ...COMPILER_PACKAGES,
  // libmpv.
  'make',
  'patch',
  'bzip2',
  'meson',
  'nasm',
  'python3-jinja2',
  // The installer.
  'nsis',
];

/** Fails with what to do where an app for Windows cannot be built. */
export async function requireWindowsBuild(task: Task): Promise<void> {
  if (process.platform !== 'linux' || process.arch !== 'x64') {
    throw new FixableError(
      'An app for Windows is built on Linux, with an x86-64 processor',
      'Run it on such a computer, in a container or in WSL: docs/windows.md.',
    );
  }
  await requirePackages(task, WINDOWS_PACKAGES, 'The build');
}
