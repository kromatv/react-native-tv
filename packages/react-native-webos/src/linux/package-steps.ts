import { statSync } from 'node:fs';
import { mkdir, rm } from 'node:fs/promises';
import { join } from 'node:path';
import { claimGeneratedDir } from '../app/webos-dir.ts';
import { bundleApp } from '../bundle/bundle-app.ts';
import { formatSize } from '../cli/format.ts';
import type { Reporter } from '../cli/reporter.ts';
import { computerRuntimeSteps } from '../computer/computer-runtime.ts';
import { fileTitle } from '../computer/file-title.ts';
import { ensureLibmpv } from '../computer/mpv.ts';
import { platformMetroIssue } from '../metro/metro-platforms.ts';
import { LINUX_PLATFORM } from '../metro/runtime-platform.ts';
import { appSetupSteps, dataFileSteps } from '../pipeline/package-steps.ts';
import { stageLinuxApp } from './app-dir.ts';
import { writeAppImage } from './app-image.ts';
import type { LinuxProject } from './linux-project.ts';
import { writeReleaseFiles } from './release-files.ts';
import { requireLinuxBuild } from './requirements.ts';

const PROGRAM = 'rn-linux';
const METRO_HINT =
  'Wrap the Metro config with withTV from @kromatv/react-native-tv/metro, or with withLinux from @kromatv/react-native-webos/linux/metro.';

const sizeOf = (file: string) => formatSize(statSync(file).size);

/**
 * Builds the app's directory, from scratch or incrementally, and returns its
 * path: the native runtime, the video player, the bytecode bundle and the data
 * files, with an `AppRun` that starts them.
 */
export async function linuxAppSteps(reporter: Reporter, app: LinuxProject): Promise<string> {
  const { config, linuxDir } = app;
  claimGeneratedDir(linuxDir, PROGRAM);
  await reporter.step('Computer', (task) => requireLinuxBuild(task));
  await appSetupSteps(reporter, app, LINUX_PLATFORM, (root) =>
    platformMetroIssue(root, LINUX_PLATFORM, METRO_HINT),
  );
  const runtime = await computerRuntimeSteps(reporter, app, { target: 'linux' });
  const mpv = await reporter.step(
    'Video player',
    (task) => ensureLibmpv(task, 'linux'),
    ({ library }) => sizeOf(library),
  );
  const bundle = await reporter.step(
    'JavaScript bundle',
    (task) => bundleApp(task, app, join(linuxDir, 'build', 'bundle'), LINUX_PLATFORM),
    ({ bytecode }) => sizeOf(bytecode),
  );
  const data = await dataFileSteps(reporter, config.locales);
  const appDir = join(linuxDir, 'build', 'app');
  await reporter.step('App directory', () =>
    stageLinuxApp({ app, runtime, mpv, bundle, log: null, ...data }, appDir),
  );
  return appDir;
}

/**
 * Packs the directory of {@link linuxAppSteps} into one file, an AppImage, and
 * returns its path. When the app has an `updates` address, what it serves is
 * written beside it.
 */
export async function linuxPackageSteps(reporter: Reporter, app: LinuxProject): Promise<string> {
  const { config, linuxDir } = app;
  const appDir = await linuxAppSteps(reporter, app);
  const release = join(linuxDir, 'release');
  await rm(release, { recursive: true, force: true });
  await mkdir(release, { recursive: true });
  const appImage = join(release, `${fileTitle(config)}-${config.version}-x86_64.AppImage`);
  await reporter.step(
    'AppImage',
    (task) => writeAppImage(task, appDir, appImage),
    () => sizeOf(appImage),
  );
  const { updates } = config;
  if (updates !== undefined) {
    await reporter.step('Installer and feed', () =>
      writeReleaseFiles({ ...config, updates }, appImage, release),
    );
  }
  return appImage;
}
