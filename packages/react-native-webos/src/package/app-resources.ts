import { copyFile, cp, mkdir, writeFile } from 'node:fs/promises';
import { basename, join } from 'node:path';
import type { AppBundle } from '../bundle/bundle-app.ts';
import { NOTICES_FILE } from '../package-paths.ts';
import { writeAppConfig } from './app-config-file.ts';
import {
  RUNTIME_CONFIG_FILE,
  runtimeConfig,
  type LogEndpoint,
  type RuntimeAppConfig,
} from './runtime-config.ts';

/** The CA bundle the runtime's TLS trusts, in the resource directory. */
export const CA_BUNDLE_FILE = 'cacert.pem';

/** What the runtime reads at run time: the bundle, its config and its data files. */
export interface AppResources {
  readonly app: { readonly root: string; readonly config: RuntimeAppConfig };
  readonly bundle: AppBundle;
  readonly log: LogEndpoint | null;
  /** The ICU data the runtime reads, `icudt<major>l.dat`. */
  readonly icuData: string;
  /** Mozilla's root certificates, as one PEM file. */
  readonly caBundle: string;
}

/** Writes the resource directory of a package to `dir`. */
export async function writeAppResources(inputs: AppResources, dir: string): Promise<void> {
  const { app, bundle } = inputs;
  const bytecode = basename(bundle.bytecode);
  await mkdir(dir, { recursive: true });
  await copyFile(bundle.bytecode, join(dir, bytecode));
  await copyFile(inputs.icuData, join(dir, basename(inputs.icuData)));
  await copyFile(inputs.caBundle, join(dir, CA_BUNDLE_FILE));
  await copyFile(NOTICES_FILE, join(dir, basename(NOTICES_FILE)));
  await cp(bundle.assetsDir, join(dir, 'assets'), { recursive: true });
  const config = runtimeConfig(bytecode, inputs.log, app.config, bundle.bundleUrl);
  await writeFile(join(dir, RUNTIME_CONFIG_FILE), `${JSON.stringify(config, null, 2)}\n`);
  await writeAppConfig(app.root, dir);
}
