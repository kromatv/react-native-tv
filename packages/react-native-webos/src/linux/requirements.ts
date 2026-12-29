import { FixableError } from '../errors.ts';
import { COMPILER_PACKAGES, LIBRARY_PACKAGES, requirePackages } from '../simulator/requirements.ts';
import type { Task } from '../task.ts';

const LINUX_PACKAGES = [
  ...COMPILER_PACKAGES,
  ...LIBRARY_PACKAGES,
  // SDL's Wayland, controller and D-Bus support.
  'libwayland-dev',
  'wayland-protocols',
  'libudev-dev',
  'libdbus-1-dev',
  // libmpv, and the driver and sound server it talks to.
  'make',
  'patch',
  'bzip2',
  'meson',
  'nasm',
  'python3-jinja2',
  'hwdata',
  'libva-dev',
  'libdrm-dev',
  'libgbm-dev',
  'libpulse-dev',
  // libplacebo includes its header with Vulkan off too.
  'libvulkan-dev',
  'squashfs-tools',
];

/** Fails with what to do where an app for a Linux computer cannot be built. */
export async function requireLinuxBuild(task: Task): Promise<void> {
  if (process.platform !== 'linux' || process.arch !== 'x64') {
    throw new FixableError(
      'An app for a Linux computer is built on one, with an x86-64 processor',
      'Run it on such a computer, or in a container: docs/linux.md.',
    );
  }
  await requirePackages(task, LINUX_PACKAGES, 'The build');
}
