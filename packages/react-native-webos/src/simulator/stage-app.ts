import { existsSync } from 'node:fs';
import { cp, copyFile, mkdir, rename, rm, writeFile } from 'node:fs/promises';
import { basename, join } from 'node:path';
import type { AppProject } from '../app/app-project.ts';
import { BYTECODE_FILE } from '../bundle/bundle-app.ts';
import { writeAppConfig } from '../package/app-config-file.ts';
import { RUNTIME_CONFIG_FILE, runtimeConfig, type LogEndpoint } from '../package/runtime-config.ts';
import { CA_BUNDLE_FILE } from '../package/app-resources.ts';
import type { SimulatorInstance } from './instance.ts';
import { instanceFiles } from './paths.ts';

/** What the simulator runs: Hermes bytecode and, from `rn-webos bundle`, its assets. */
export interface SimulatorBundle {
  readonly bytecode: string;
  readonly assetsDir?: string;
  /** A dev server the runtime loads the bundle from instead. */
  readonly bundleUrl?: string;
}

/** What an instance runs besides the bundle: its runtime build, and the ICU data and root certificates it reads. */
export interface SimulatorRuntime {
  readonly key: string;
  readonly icuData: string;
  readonly caBundle: string;
}

async function writeResources(
  dir: string,
  app: AppProject,
  bundle: SimulatorBundle,
  log: LogEndpoint,
  runtime: SimulatorRuntime,
) {
  await copyFile(bundle.bytecode, join(dir, BYTECODE_FILE));
  await copyFile(runtime.icuData, join(dir, basename(runtime.icuData)));
  await copyFile(runtime.caBundle, join(dir, CA_BUNDLE_FILE));
  await writeAppConfig(app.root, dir);
  if (bundle.assetsDir !== undefined && existsSync(bundle.assetsDir)) {
    await cp(bundle.assetsDir, join(dir, 'assets'), { recursive: true, dereference: true });
  }
  const config = runtimeConfig(BYTECODE_FILE, log, app.config, bundle.bundleUrl);
  await writeFile(join(dir, RUNTIME_CONFIG_FILE), `${JSON.stringify(config, null, 2)}\n`);
}

/**
 * Replaces the app staged in `instance` with `bundle` and `app`'s config, laid
 * out as a TV package's `res` directory with the ICU data and the root
 * certificates, to run on the runtime build `runtime` names. `log` streams the app's logs to this
 * computer's log server.
 */
export async function stageApp(
  instance: SimulatorInstance,
  app: AppProject,
  bundle: SimulatorBundle,
  log: LogEndpoint,
  runtime: SimulatorRuntime,
): Promise<void> {
  const files = instanceFiles(instance.name);
  const staging = join(files.dir, 'app.staging');
  await rm(staging, { recursive: true, force: true });
  await mkdir(staging, { recursive: true });
  await writeResources(staging, app, bundle, log, runtime);
  await rm(files.app, { recursive: true, force: true });
  await rename(staging, files.app);
  await writeFile(files.runtime, `${runtime.key}\n`);
}
