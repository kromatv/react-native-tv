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
import { WINDOWS_PLATFORM } from '../metro/runtime-platform.ts';
import { appSetupSteps, dataFileSteps } from '../pipeline/package-steps.ts';
import { stageWindowsApp } from './app-dir.ts';
import { writeExecutableResources, type ExecutableResources } from './executable-resources.ts';
import { writeInstaller } from './installer.ts';
import { writePackageFile } from './package-file.ts';
import { requireWindowsBuild } from './requirements.ts';
import type { WindowsProject } from './windows-project.ts';

const PROGRAM = 'rn-windows';
const METRO_HINT =
  'Wrap the Metro config with withTV from @kromatv/react-native-tv/metro, or with withWindows from @kromatv/react-native-webos/windows/metro.';

const sizeOf = (file: string) => formatSize(statSync(file).size);

/** An executable of the app, and the icon and names in it. */
interface WindowsRuntime {
  readonly runtime: string;
  readonly resources: ExecutableResources;
}

/** Compiles the runtime into the app's own executable, its icon and names in it. */
export async function windowsRuntimeSteps(
  reporter: Reporter,
  app: WindowsProject,
): Promise<WindowsRuntime> {
  claimGeneratedDir(app.windowsDir, PROGRAM);
  await reporter.step('Computer', (task) => requireWindowsBuild(task, app.config));
  const resources = await writeExecutableResources(app, join(app.windowsDir, 'build', 'resources'));
  const runtime = await computerRuntimeSteps(reporter, app, {
    target: 'windows',
    definitions: { RN_WEBOS_APP_RESOURCES: resources.script },
  });
  return { runtime, resources };
}

async function appDirSteps(
  reporter: Reporter,
  app: WindowsProject,
  runtime: string,
): Promise<string> {
  const build = join(app.windowsDir, 'build');
  const mpv = await reporter.step(
    'Video player',
    (task) => ensureLibmpv(task, 'windows'),
    ({ library }) => sizeOf(library),
  );
  const bundle = await reporter.step(
    'JavaScript bundle',
    (task) => bundleApp(task, app, join(build, 'bundle'), WINDOWS_PLATFORM),
    ({ bytecode }) => sizeOf(bytecode),
  );
  const data = await dataFileSteps(reporter, app.config.locales);
  const appDir = join(build, 'app');
  await reporter.step('App directory', (task) =>
    stageWindowsApp(task, { app, runtime, mpv, bundle, log: null, ...data }, appDir),
  );
  return appDir;
}

/**
 * Builds the app, from scratch or incrementally, into one program that
 * installs it and, for an app with `msi` settings, a Windows Installer
 * package. Returns their paths, the program first.
 */
export async function windowsPackageSteps(
  reporter: Reporter,
  app: WindowsProject,
): Promise<string[]> {
  const { config, windowsDir } = app;
  await appSetupSteps(reporter, app, WINDOWS_PLATFORM, (root) =>
    platformMetroIssue(root, WINDOWS_PLATFORM, METRO_HINT),
  );
  const { runtime, resources } = await windowsRuntimeSteps(reporter, app);
  const appDir = await appDirSteps(reporter, app, runtime);
  const release = join(windowsDir, 'release');
  await rm(release, { recursive: true, force: true });
  await mkdir(release, { recursive: true });
  const name = join(release, `${fileTitle(config)}-${config.version}-x64`);
  const installer = `${name}-setup.exe`;
  await reporter.step(
    'Installer',
    (task) => writeInstaller(task, { app, appDir, resources }, installer),
    () => sizeOf(installer),
  );
  if (config.msi === undefined) return [installer];
  const msi = `${name}.msi`;
  await reporter.step(
    'Installer package',
    (task) => writePackageFile(task, { app, appDir, resources }, msi),
    () => sizeOf(msi),
  );
  return [installer, msi];
}
