import { FixableError } from '../errors.ts';
import { COMPILER_PACKAGES, requirePackages } from '../simulator/requirements.ts';
import type { Task } from '../task.ts';
import type { WindowsAppConfig } from './windows-project.ts';

const WINDOWS_PACKAGES = [
  ...COMPILER_PACKAGES,
  // libmpv.
  'make',
  'patch',
  'bzip2',
  'meson',
  'nasm',
  // The installer.
  'nsis',
];

// The package of an app whose settings ask for one.
const MSI_PACKAGES = ['wixl'];

/** Fails with what to do where an app for Windows cannot be built. */
export async function requireWindowsBuild(
  task: Task,
  { msi }: Pick<WindowsAppConfig, 'msi'>,
): Promise<void> {
  if (process.platform !== 'linux' || process.arch !== 'x64') {
    throw new FixableError(
      'An app for Windows is built on Linux, with an x86-64 processor',
      'Run it on such a computer, in a container or in WSL: docs/windows.md.',
    );
  }
  const packages = msi === undefined ? WINDOWS_PACKAGES : [...WINDOWS_PACKAGES, ...MSI_PACKAGES];
  await requirePackages(task, packages, 'The build');
}
