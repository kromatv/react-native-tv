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
import { MACOS_PLATFORM } from '../metro/runtime-platform.ts';
import { appSetupSteps, dataFileSteps } from '../pipeline/package-steps.ts';
import { stageMacosApp } from './app-bundle.ts';
import { writeDiskImage } from './disk-image.ts';
import type { MacosProject } from './macos-project.ts';
import { requireMacosBuild } from './requirements.ts';

const PROGRAM = 'rn-macos';
const METRO_HINT =
  'Wrap the Metro config with withTV from @kromatv/react-native-tv/metro, or with withMacos from @kromatv/react-native-webos/macos/metro.';

const sizeOf = (file: string) => formatSize(statSync(file).size);

/** A built Mac app: its bundle, and the disk image it is given to others in. */
export interface MacosRelease {
  readonly bundle: string;
  readonly diskImage: string;
}

/** Compiles the runtime of an app for a Mac, and returns its executable. */
export async function macosRuntimeSteps(reporter: Reporter, app: MacosProject): Promise<string> {
  claimGeneratedDir(app.macosDir, PROGRAM);
  await reporter.step('Computer', async () => requireMacosBuild());
  return computerRuntimeSteps(reporter, app, { target: 'macos' });
}

async function bundleSteps(
  reporter: Reporter,
  app: MacosProject,
  runtime: string,
): Promise<string> {
  const mpv = await reporter.step(
    'Video player',
    (task) => ensureLibmpv(task, 'macos'),
    ({ library }) => sizeOf(library),
  );
  const javascript = await reporter.step(
    'JavaScript bundle',
    (task) => bundleApp(task, app, join(app.macosDir, 'build', 'bundle'), MACOS_PLATFORM),
    ({ bytecode }) => sizeOf(bytecode),
  );
  const data = await dataFileSteps(reporter, app.config.locales);
  const bundle = join(app.macosDir, 'release', `${app.config.title}.app`);
  const inputs = { app, runtime, mpv, bundle: javascript, log: null, ...data };
  await reporter.step('App', (task) => stageMacosApp(task, inputs, bundle));
  return bundle;
}

/** Builds the app, from scratch or incrementally, into a bundle and a disk image that holds it. */
export async function macosPackageSteps(
  reporter: Reporter,
  app: MacosProject,
): Promise<MacosRelease> {
  const { config, macosDir } = app;
  await appSetupSteps(reporter, app, MACOS_PLATFORM, (root) =>
    platformMetroIssue(root, MACOS_PLATFORM, METRO_HINT),
  );
  const runtime = await macosRuntimeSteps(reporter, app);
  const release = join(macosDir, 'release');
  await rm(release, { recursive: true, force: true });
  await mkdir(release, { recursive: true });
  const bundle = await bundleSteps(reporter, app, runtime);
  const diskImage = join(release, `${fileTitle(config)}-${config.version}-arm64.dmg`);
  const workDir = join(macosDir, 'build', 'disk-image');
  await reporter.step(
    'Disk image',
    (task) => writeDiskImage(task, { bundle, workDir }, diskImage),
    () => sizeOf(diskImage),
  );
  return { bundle, diskImage };
}
