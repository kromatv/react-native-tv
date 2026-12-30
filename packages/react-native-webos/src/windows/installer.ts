import { join } from 'node:path';
import { MPV_LIBRARY } from '../computer/mpv.ts';
import { RUNTIME_DIR } from '../package-paths.ts';
import type { Task } from '../task.ts';
import { executableName } from './app-dir.ts';
import type { ExecutableResources } from './executable-resources.ts';
import type { WindowsProject } from './windows-project.ts';

const SCRIPT = join(RUNTIME_DIR, 'windows', 'app', 'installer.nsi');

/** What an installer is written from. */
export interface InstallerInputs {
  readonly app: WindowsProject;
  /** The directory it installs. */
  readonly appDir: string;
  readonly resources: ExecutableResources;
}

/**
 * Packs the app's directory into one program at `target` that installs the app
 * for the user who opens it, and removes it from Windows' settings.
 */
export async function writeInstaller(
  task: Task,
  { app, appDir, resources }: InstallerInputs,
  target: string,
): Promise<void> {
  const { packageId, title, version, replaces, installer, msi } = app.config;
  const definitions = {
    APP_ID: packageId,
    APP_NAME: title,
    APP_VERSION: version,
    APP_EXECUTABLE: executableName(app),
    APP_DIR: appDir,
    APP_ICON: resources.icon,
    OUTPUT: target,
    ...(replaces !== undefined && { REPLACED_APP: replaces }),
    ...(msi !== undefined && { PACKAGE_CODE: `{${msi.upgradeCode.toUpperCase()}}` }),
    // The installer's window plays no video.
    ...(installer !== undefined && { APP_WINDOW: MPV_LIBRARY.windows }),
  };
  await task.run([
    'makensis',
    '-V2',
    '-WX',
    '-INPUTCHARSET',
    'UTF8',
    ...Object.entries(definitions).map(([name, value]) => `-D${name}=${value}`),
    SCRIPT,
  ]);
}
