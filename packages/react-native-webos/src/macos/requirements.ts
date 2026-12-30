import { installHint } from '../cli/install-hints.ts';
import { findProgram } from '../doctor/find-program.ts';
import { FixableError } from '../errors.ts';

const PROGRAMS = ['clang', 'cmake', 'ninja', 'meson', 'pkg-config', 'python3', 'git'];

/** Fails with what to do where an app for a Mac cannot be built. */
export function requireMacosBuild(): void {
  if (process.platform !== 'darwin' || process.arch !== 'arm64') {
    throw new FixableError(
      'An app for the Mac is built on a Mac with Apple silicon',
      'Apple gives its frameworks to Macs alone: docs/macos.md.',
    );
  }
  const missing = PROGRAMS.find((program) => findProgram(program) === null);
  if (missing === undefined) return;
  throw new FixableError(
    `The build needs ${missing}, which is not here`,
    missing === 'clang' ? 'xcode-select --install' : installHint(missing),
  );
}
