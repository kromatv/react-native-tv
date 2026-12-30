import { copyFile, cp, mkdir, rm } from 'node:fs/promises';
import { dirname, join } from 'node:path';
import { fileTitle } from '../computer/file-title.ts';
import { MPV_LIBRARY, type MpvBuild } from '../computer/mpv.ts';
import { writeAppResources, type AppResources } from '../package/app-resources.ts';
import { mingwStrip } from '../simulator/llvm-mingw.ts';
import type { Task } from '../task.ts';
import type { WindowsProject } from './windows-project.ts';

const GRAPHICS_LIBRARIES = ['libEGL.dll', 'libGLESv2.dll'];

/** What the directory of a Windows app is written from. */
export interface WindowsAppDirInputs extends AppResources {
  readonly app: WindowsProject;
  /** The `react-native-webos.exe` built for the app, the graphics libraries beside it. */
  readonly runtime: string;
  /** The library it plays video with. */
  readonly mpv: MpvBuild;
}

/** The name of the app's executable. */
export function executableName({ config }: WindowsProject): string {
  return `${fileTitle(config)}.exe`;
}

/**
 * Writes the directory the app is installed as to `dir`, replacing the last
 * one: the executable without its symbols, the libraries it opens, and its
 * resources.
 */
export async function stageWindowsApp(
  task: Task,
  inputs: WindowsAppDirInputs,
  dir: string,
): Promise<void> {
  const { app, runtime, mpv } = inputs;
  await rm(dir, { recursive: true, force: true });
  await mkdir(dir, { recursive: true });
  await task.run([mingwStrip(), '--strip-all', '-o', join(dir, executableName(app)), runtime]);
  for (const library of GRAPHICS_LIBRARIES) {
    await copyFile(join(dirname(runtime), library), join(dir, library));
  }
  await copyFile(mpv.library, join(dir, MPV_LIBRARY.windows));
  await cp(mpv.licenses, join(dir, 'licenses'), { recursive: true });
  await writeAppResources(inputs, join(dir, 'res'));
}
