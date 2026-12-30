import { resolve } from 'node:path';
import { z } from 'zod';
import { appIdSchema } from '../config/app-id.ts';
import { localeSchema, pngPathSchema } from '../config/webos-config.ts';
import { pluginProps } from '../config/webos-settings.ts';
import { FixableError } from '../errors.ts';
import { DEFAULT_INTL_LOCALES } from '../metro/intl-locale-data.ts';
import type { InstallerConfig, WindowConfig } from '../package/runtime-config.ts';

// It is written into shell scripts, a desktop entry and an installer, where other characters have a meaning.
const titleSchema = z
  .string()
  .regex(/^[\p{L}\p{N}][\p{L}\p{N} .+-]{0,63}$/u, 'expected letters, digits, spaces and . + -');

const versionSchema = z.string().regex(/^\d[\w.+-]{0,63}$/, 'expected a version such as 1.2.3');

/** Where an app reads whether there is a newer one, in a shell script too. */
export const feedSchema = z
  .string()
  .max(512)
  .regex(
    /^https:\/\/[\w.-]+(\/[\w.~-]+)+$/,
    'expected an https URL such as https://example.com/tv/latest.json',
  );

const pixels = z.number().int().min(320).max(7680);

const windowSchema = z
  .object({ width: pixels, height: pixels, minWidth: pixels, minHeight: pixels })
  .partial()
  .strict();

// A window that a small laptop shows whole.
const installerSchema = z
  .object({
    component: z.string().regex(/^[\w.-]{1,64}$/, 'expected the name of a registered component'),
    width: pixels.max(1200).default(880),
    height: pixels.max(720).default(560),
  })
  .strict();

const WINDOW = { width: 1280, height: 800, minWidth: 960, minHeight: 600 };

/** The window an app opens in, before its user changes it: `asked` over a common size. */
export function windowConfig(
  title: string,
  asked: z.infer<typeof windowSchema> = {},
): WindowConfig {
  return { title, ...WINDOW, ...asked };
}

function installerConfig(
  asked: z.infer<typeof installerSchema> | undefined,
): InstallerConfig | undefined {
  if (asked === undefined) return undefined;
  const { component, width, height } = asked;
  return { appKey: component, width, height };
}

/** The settings an app has on every computer. */
export const COMPUTER_SETTINGS = {
  package: appIdSchema,
  title: titleSchema.optional(),
  version: versionSchema.optional(),
  icon: pngPathSchema.optional(),
  locales: z.array(localeSchema).min(1).optional(),
  window: windowSchema.optional(),
  installer: installerSchema.optional(),
};

type ComputerSettings = z.infer<z.ZodObject<typeof COMPUTER_SETTINGS>>;

const expoSchema = z.object({
  name: titleSchema,
  version: versionSchema.default('1.0.0'),
  icon: pngPathSchema.optional(),
  plugins: z.unknown().optional(),
});

/** What an app is built from on every computer, defaults applied. */
export interface ComputerAppConfig {
  /** The app id, which names its data directory. */
  readonly packageId: string;
  readonly title: string;
  readonly version: string;
  /** A PNG, relative to the app. */
  readonly icon: string | undefined;
  /** The locales `Intl` formats in, besides the root locale ICU always keeps. */
  readonly locales: readonly string[];
  /** The app's own installer; without it the system's plain windows install the app. */
  readonly installer: InstallerConfig | undefined;
}

/** The config plugin that holds an app's settings for one computer. */
export interface ComputerPlugin<Settings extends ComputerSettings> {
  /** The name an app's config lists it under in `expo.plugins`. */
  readonly name: string;
  /** The compiled file it is, which an app may name by its path instead. */
  readonly file: string;
  /** What its settings are for, as an error says it: `Linux`. */
  readonly system: string;
  readonly schema: z.ZodType<Settings>;
  /** What to do about a mistake in them. */
  readonly hint: string;
}

/** The settings of an app for one computer, as written and as they apply. */
interface ResolvedSettings<Settings> {
  readonly settings: Settings;
  readonly config: ComputerAppConfig;
}

function describeIssues(error: z.ZodError, where: string): string {
  return error.issues
    .map((issue) => `${[where, ...issue.path.map(String)].join('.')}: ${issue.message}`)
    .join('\n');
}

const whereOf = (name: string) => `plugins["${name}"]`;

/**
 * Checks the props an app gives a config plugin, so `expo config` and `expo
 * start` report a mistake in them. Throws an error that names every one.
 */
export function checkPluginProps<Settings extends ComputerSettings>(
  { name, schema }: ComputerPlugin<Settings>,
  props: unknown,
): void {
  if (props === undefined) return;
  const parsed = schema.safeParse(props);
  if (parsed.success) return;
  throw new Error(`Invalid ${name} props:\n${describeIssues(parsed.error, whereOf(name))}`);
}

/**
 * Resolves the settings of `plugin` in `expo`, the Expo config of the app at
 * `root`, against its Expo-wide fields. A {@link FixableError} names every bad
 * field.
 */
export function resolveSettings<Settings extends ComputerSettings>(
  plugin: ComputerPlugin<Settings>,
  root: string,
  expo: unknown,
): ResolvedSettings<Settings> {
  const { name, file, system, schema, hint } = plugin;
  const base = expoSchema.safeParse(expo);
  if (!base.success) throw new FixableError(describeIssues(base.error, 'expo'), hint);
  const isPlugin = (entry: string) =>
    entry === name || (entry.startsWith('.') && resolve(root, entry) === file);
  const props = pluginProps(base.data.plugins, isPlugin);
  if (props === undefined) {
    throw new FixableError(
      `The app has no ${system} settings: add ["${name}", { "package": "com.example.myapp" }] to expo.plugins`,
      hint,
    );
  }
  const parsed = schema.safeParse(props);
  if (!parsed.success) throw new FixableError(describeIssues(parsed.error, whereOf(name)), hint);
  const settings = parsed.data;
  return {
    settings,
    config: {
      packageId: settings.package,
      title: settings.title ?? base.data.name,
      version: settings.version ?? base.data.version,
      icon: settings.icon ?? base.data.icon,
      locales: [...new Set(settings.locales ?? DEFAULT_INTL_LOCALES)],
      installer: installerConfig(settings.installer),
    },
  };
}
