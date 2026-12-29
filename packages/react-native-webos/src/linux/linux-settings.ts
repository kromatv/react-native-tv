import { resolve } from 'node:path';
import { z } from 'zod';
import { fileURLToPath } from 'node:url';
import { appIdSchema } from '../config/app-id.ts';
import { localeSchema, pngPathSchema } from '../config/webos-config.ts';

/** The name an app's config lists the Linux plugin under in `expo.plugins`. */
export const LINUX_PLUGIN = '@kromatv/react-native-webos/linux/plugin';

/** How an issue in the plugin's props is named. */
export const PLUGIN_WHERE = `plugins["${LINUX_PLUGIN}"]`;

const PLUGIN_FILE = fileURLToPath(new URL('../../dist/linux/plugin.js', import.meta.url));

// It is written into shell scripts and a desktop entry, where other characters have a meaning.
const feedSchema = z
  .string()
  .max(512)
  .regex(
    /^https:\/\/[\w.-]+(\/[\w.~-]+)+$/,
    'expected an https URL such as https://example.com/tv/latest.json',
  );

/** The name of the app, which its menu entry and its files carry too. */
export const linuxTitleSchema = z
  .string()
  .regex(/^[\p{L}\p{N}][\p{L}\p{N} .+-]{0,63}$/u, 'expected letters, digits, spaces and . + -');

/** The app's version. */
export const linuxVersionSchema = z
  .string()
  .regex(/^\d[\w.+-]{0,63}$/, 'expected a version such as 1.2.3');

const artworkSchema = z
  .object({
    portrait: pngPathSchema.optional(),
    landscape: pngPathSchema.optional(),
    hero: pngPathSchema.optional(),
    logo: pngPathSchema.optional(),
  })
  .strict();

/** The app's pictures in the Steam library, each a path in the app. */
export type SteamArtwork = z.infer<typeof artworkSchema>;

/** The Linux settings: the config plugin's props. */
export const linuxSettingsSchema = z
  .object({
    package: appIdSchema,
    title: linuxTitleSchema.optional(),
    version: linuxVersionSchema.optional(),
    icon: pngPathSchema.optional(),
    locales: z.array(localeSchema).min(1).optional(),
    updates: feedSchema.optional(),
    steam: artworkSchema.optional(),
  })
  .strict();

/** Whether a `plugins` entry of the app at `root` is this plugin, by its name or by a path to it. */
export function isLinuxPluginEntry(root: string, name: string): boolean {
  return name === LINUX_PLUGIN || (name.startsWith('.') && resolve(root, name) === PLUGIN_FILE);
}

/** Every problem with a set of Linux settings, one per line; null when there is none. */
export function linuxSettingsIssues(settings: unknown): string | null {
  const parsed = linuxSettingsSchema.safeParse(settings);
  return parsed.success ? null : describeIssues(parsed.error, PLUGIN_WHERE);
}

/** Each issue on a line of its own, named from `where`. */
export function describeIssues(error: z.ZodError, where: string): string {
  return error.issues
    .map((issue) => `${[where, ...issue.path.map(String)].join('.')}: ${issue.message}`)
    .join('\n');
}
