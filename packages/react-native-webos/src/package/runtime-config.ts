import { z } from 'zod';

/** The file the native host reads at startup, from the package's `res` directory. */
export const RUNTIME_CONFIG_FILE = 'react-native-webos.json';

/** The port a development build streams its logs to, unless told otherwise. */
export const DEFAULT_LOG_PORT = 8099;

/** Where a development build streams its logs. */
export interface LogEndpoint {
  readonly host: string;
  readonly port: number;
}

const pointsSchema = z.number().int().positive();

const windowSchema = z.object({
  title: z.string().min(1),
  width: pointsSchema,
  height: pointsSchema,
  minWidth: pointsSchema,
  minHeight: pointsSchema,
});

/** The window of an app on a computer, in points; without one it fills the screen. */
export type WindowConfig = z.infer<typeof windowSchema>;

const installerSchema = z.object({
  appKey: z.string().min(1),
  width: pointsSchema,
  height: pointsSchema,
});

/** The component an app registered for its installer, and the size of its window in points. */
export type InstallerConfig = z.infer<typeof installerSchema>;

const updatesSchema = z.object({
  feed: z.url(),
  publicKey: z.string().min(1),
  version: z.string().min(1),
});

/** Where an app on a computer finds its updates, and the version it is. */
export type UpdatesConfig = z.infer<typeof updatesSchema>;

/** What the runtime reads of an app's own settings. */
export interface RuntimeAppConfig {
  readonly packageId: string;
  readonly window?: WindowConfig;
  readonly installer?: InstallerConfig | undefined;
  readonly updates?: UpdatesConfig;
}

const runtimeConfigSchema = z.object({
  appKey: z.string().min(1),
  packageId: z.string().min(1),
  bundleFile: z.string().min(1),
  bundleUrl: z.url().optional(),
  development: z.boolean(),
  log: z.object({ host: z.string().min(1), port: z.number().int().min(1).max(65535) }).optional(),
  window: windowSchema.optional(),
  installer: installerSchema.optional(),
  updates: updatesSchema.optional(),
});

type RuntimeConfig = z.infer<typeof runtimeConfigSchema>;

/**
 * The runtime config of a package. A development build streams its logs and
 * shows fatal JavaScript errors on screen; a release one does neither. With a
 * `bundleUrl`, the runtime loads the bundle from that dev server.
 */
export function runtimeConfig(
  bundleFile: string,
  log: LogEndpoint | null,
  config: RuntimeAppConfig,
  bundleUrl?: string,
): RuntimeConfig {
  return runtimeConfigSchema.parse({
    appKey: 'main',
    packageId: config.packageId,
    bundleFile,
    ...(bundleUrl === undefined ? {} : { bundleUrl }),
    development: log !== null,
    ...(log === null ? {} : { log: { host: log.host, port: log.port } }),
    window: config.window,
    installer: config.installer,
    updates: config.updates,
  });
}
