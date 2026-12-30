import { copyFile, cp, mkdir, rm, writeFile } from 'node:fs/promises';
import { dirname, join } from 'node:path';
import { fileTitle } from '../computer/file-title.ts';
import { MPV_LIBRARY, type MpvBuild } from '../computer/mpv.ts';
import { writeAppResources, type AppResources } from '../package/app-resources.ts';
import type { Task } from '../task.ts';
import { writeIconFile } from './icon-file.ts';
import type { MacosAppConfig, MacosProject } from './macos-project.ts';
import { propertyList } from './property-list.ts';

/** The oldest macOS an app runs on, which `runtime/CMakeLists.txt` and `runtime/mpv/macos.sh` compile for. */
const OLDEST_MACOS = '14.0';
const ICON_FILE = 'app.icns';
const GRAPHICS_LIBRARIES = ['libEGL.dylib', 'libGLESv2.dylib'];

/** What the bundle of a Mac app is written from. */
export interface MacosAppInputs extends AppResources {
  readonly app: MacosProject;
  /** The `react-native-webos` executable built for the app, the graphics libraries beside it. */
  readonly runtime: string;
  /** The library it plays video with. */
  readonly mpv: MpvBuild;
}

/** The `Info.plist` of an app. What the app adds itself comes last, and wins. */
export function infoPlist(config: MacosAppConfig): string {
  const { packageId, title, version } = config;
  return propertyList({
    CFBundleDevelopmentRegion: 'en',
    CFBundleDisplayName: title,
    CFBundleExecutable: fileTitle(config),
    CFBundleIconFile: ICON_FILE,
    CFBundleIdentifier: packageId,
    CFBundleInfoDictionaryVersion: '6.0',
    CFBundleName: title,
    CFBundlePackageType: 'APPL',
    CFBundleShortVersionString: version.split(/[-+]/)[0] ?? version,
    CFBundleVersion: version,
    LSMinimumSystemVersion: OLDEST_MACOS,
    NSHighResolutionCapable: true,
    NSSupportsAutomaticGraphicsSwitching: true,
    ...config.infoPlist,
  });
}

// An Apple silicon Mac starts no program without a signature. This one names nobody.
const sign = (task: Task, path: string) => task.run(['codesign', '--force', '--sign', '-', path]);

/**
 * Writes the app to `bundle`, a directory whose name ends in `.app`, replacing
 * the last one: the executable without its symbols, the libraries it opens,
 * its icon and its resources.
 */
export async function stageMacosApp(
  task: Task,
  inputs: MacosAppInputs,
  bundle: string,
): Promise<void> {
  const { app, runtime, mpv } = inputs;
  const contents = join(bundle, 'Contents');
  const frameworks = join(contents, 'Frameworks');
  const resources = join(contents, 'Resources');
  const executable = join(contents, 'MacOS', fileTitle(app.config));
  await rm(bundle, { recursive: true, force: true });
  for (const dir of [dirname(executable), frameworks, resources]) {
    await mkdir(dir, { recursive: true });
  }
  await writeFile(join(contents, 'Info.plist'), infoPlist(app.config));
  await writeIconFile(task, app, join(resources, ICON_FILE));
  await writeAppResources(inputs, join(resources, 'res'));
  await cp(mpv.licenses, join(resources, 'licenses'), { recursive: true });
  for (const library of GRAPHICS_LIBRARIES) {
    await copyFile(join(dirname(runtime), library), join(frameworks, library));
  }
  await copyFile(mpv.library, join(frameworks, MPV_LIBRARY.macos));
  await task.run(['strip', '-x', '-o', executable, runtime]);
  for (const library of [...GRAPHICS_LIBRARIES, MPV_LIBRARY.macos]) {
    await sign(task, join(frameworks, library));
  }
  await sign(task, bundle);
}
