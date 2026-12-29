import { existsSync } from 'node:fs';
import { createRequire } from 'node:module';
import { join, resolve } from 'node:path';
import { z } from 'zod';
import { FixableError } from '../errors.ts';
import { resolveAppPackages, type AppPackages } from './app-packages.ts';
import { readExpoConfig } from './expo-config.ts';

/** An Expo app on disk, before the settings of one platform are read from its config. */
export interface ExpoApp {
  readonly root: string;
  /** Its Expo config, as `expo/config` returns it. */
  readonly config: unknown;
  readonly entryFile: string;
  readonly packages: AppPackages;
}

/** Which app {@link openExpoApp} reads, and for whom. */
export interface ExpoAppRequest {
  readonly root: string;
  /** An absolute path that replaces the entry file Expo resolves from the app. */
  readonly entry?: string;
  /** The platform its entry file is resolved for. */
  readonly platform: string;
  /** The command that asks, named in what it tells to fix. */
  readonly program: string;
}

type ResolveEntryPoint = (root: string, options: { platform: string }) => unknown;

const isFunction = (value: unknown) => typeof value === 'function';
const pathsModuleSchema = z.object({ resolveEntryPoint: z.custom<ResolveEntryPoint>(isFunction) });

function readAppConfig(root: string): unknown {
  try {
    return readExpoConfig(root);
  } catch (error) {
    const reason = error instanceof Error ? error.message : String(error);
    throw new FixableError(
      `Could not read the app config: ${reason}`,
      'Fix app.json (or app.config.js).',
    );
  }
}

function resolveEntryFile(root: string, platform: string): string {
  const requireFromApp = createRequire(join(root, 'package.json'));
  const { resolveEntryPoint } = pathsModuleSchema.parse(requireFromApp('expo/config/paths'));
  const entry = z.string().nullable().parse(resolveEntryPoint(root, { platform }));
  if (entry !== null) return entry;
  throw new FixableError('The app has no entry file', 'Set "main" in package.json.');
}

function checkEntryFile(entry: string): string {
  if (existsSync(entry)) return entry;
  throw new FixableError(
    `The entry file ${entry} does not exist`,
    'Check the path given to --entry.',
  );
}

/** Reads the Expo app at a directory: its config, entry file and native packages. */
export function openExpoApp(request: ExpoAppRequest): ExpoApp {
  const root = resolve(request.root);
  if (!existsSync(join(root, 'package.json'))) {
    throw new FixableError(
      `${root} is not an app: it has no package.json`,
      `Run ${request.program} in your app's directory, or pass --project <dir>.`,
    );
  }
  const packages = resolveAppPackages(root);
  return {
    root,
    packages,
    config: readAppConfig(root),
    entryFile:
      request.entry === undefined
        ? resolveEntryFile(root, request.platform)
        : checkEntryFile(request.entry),
  };
}
