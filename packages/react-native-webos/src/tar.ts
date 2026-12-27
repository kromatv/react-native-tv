import { join } from 'node:path';

/**
 * The `tar` to run: on Windows the system's own, by its path, since the one
 * Git puts on PATH takes the `C:` of a path for the name of another computer.
 */
export function tarProgram(env: NodeJS.ProcessEnv = process.env): string {
  if (process.platform !== 'win32') return 'tar';
  return join(env.SystemRoot ?? String.raw`C:\Windows`, 'System32', 'tar.exe');
}
