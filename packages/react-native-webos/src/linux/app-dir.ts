import { chmod, copyFile, cp, mkdir, rm, writeFile } from 'node:fs/promises';
import { join, resolve } from 'node:path';
import { readPng } from '../package/app-icons.ts';
import { writeAppResources, type AppResources } from '../package/app-resources.ts';
import { encodePng } from '../package/png-encode.ts';
import { decodePng, pngSize, type RgbaImage } from '../package/png-image.ts';
import { fitImage } from '../package/scale-image.ts';
import { stripExecutable } from '../package/strip-executable.ts';
import { RUNTIME_EXECUTABLE } from '../runtime/build-runtime.ts';
import { appEnvironment, APP_FILES_DIR, writeFilled } from './app-files.ts';
import type { LinuxProject } from './linux-project.ts';
import { MPV_LIBRARY, type MpvBuild } from './mpv.ts';

const ICON_SIZE = 512;
const DEFAULT_ICON_COLOR = [38, 41, 48, 255] as const;
const PICTURE_HINT = 'Fix its path in the Linux settings of app.json.';
const SETUP_FILES = [
  'setup.sh',
  'offer.sh',
  'install.sh',
  'uninstall.sh',
  'update.sh',
  'steam_library.py',
];

/** What an app directory is written from. */
export interface LinuxAppDirInputs extends AppResources {
  readonly app: LinuxProject;
  /** The `react-native-webos` executable built for a Linux computer. */
  readonly runtime: string;
  /** The library it plays video with. */
  readonly mpv: MpvBuild;
}

function plainIcon(): RgbaImage {
  const pixels = new Uint8Array(ICON_SIZE * ICON_SIZE * 4);
  for (let at = 0; at < pixels.byteLength; at += 4) pixels.set(DEFAULT_ICON_COLOR, at);
  return { width: ICON_SIZE, height: ICON_SIZE, pixels };
}

async function appIcon({ root, config }: LinuxProject): Promise<Buffer | Uint8Array> {
  const use = { what: 'app icon', hint: PICTURE_HINT };
  const source =
    config.icon === undefined ? plainIcon() : await readPng(root, config.icon, use, decodePng);
  return encodePng(fitImage(source, ICON_SIZE, ICON_SIZE));
}

async function writeSteamArtwork({ root, config }: LinuxProject, dir: string): Promise<void> {
  await mkdir(dir, { recursive: true });
  for (const [name, path] of Object.entries(config.steam)) {
    if (path === undefined) continue;
    await readPng(root, path, { what: `Steam ${name} picture`, hint: PICTURE_HINT }, pngSize);
    await copyFile(resolve(root, path), join(dir, `${name}.png`));
  }
}

async function writeSetup(app: LinuxProject, icon: Uint8Array, dir: string): Promise<void> {
  const { packageId, title } = app.config;
  await mkdir(dir, { recursive: true });
  await writeFile(join(dir, 'app.env'), appEnvironment(app.config));
  await writeFile(join(dir, 'icon.png'), icon);
  await writeFilled('menu.desktop', join(dir, 'menu.desktop'), { ID: packageId, NAME: title });
  for (const file of SETUP_FILES) {
    await copyFile(join(APP_FILES_DIR, file), join(dir, file));
    await chmod(join(dir, file), 0o755);
  }
  await writeSteamArtwork(app, join(dir, 'steam'));
}

/**
 * Writes the directory an AppImage holds to `dir`, replacing the last one: the
 * executable without its symbols, the player's library, the resources, and
 * the scripts that install and update the app.
 */
export async function stageLinuxApp(inputs: LinuxAppDirInputs, dir: string): Promise<void> {
  const { app } = inputs;
  const { packageId, title } = app.config;
  await rm(dir, { recursive: true, force: true });
  await mkdir(join(dir, 'usr', 'bin'), { recursive: true });
  await mkdir(join(dir, 'usr', 'lib'), { recursive: true });
  const executable = join(dir, 'usr', 'bin', RUNTIME_EXECUTABLE);
  await copyFile(inputs.runtime, executable);
  stripExecutable(executable);
  await chmod(executable, 0o755);
  await copyFile(inputs.mpv.library, join(dir, 'usr', 'lib', MPV_LIBRARY));
  await cp(inputs.mpv.licenses, join(dir, 'usr', 'share', 'licenses'), { recursive: true });
  await writeAppResources(inputs, join(dir, 'usr', 'share', 'app'));
  const icon = await appIcon(app);
  await writeSetup(app, icon, join(dir, 'usr', 'share', 'setup'));
  await writeFile(join(dir, `${packageId}.png`), icon);
  await writeFile(join(dir, '.DirIcon'), icon);
  await writeFilled('menu.desktop', join(dir, `${packageId}.desktop`), {
    ID: packageId,
    NAME: title,
    EXEC: 'AppRun',
    ICON: packageId,
  });
  await copyFile(join(APP_FILES_DIR, 'AppRun'), join(dir, 'AppRun'));
  await chmod(join(dir, 'AppRun'), 0o755);
}
