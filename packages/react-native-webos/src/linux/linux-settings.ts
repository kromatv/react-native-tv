import { fileURLToPath } from 'node:url';
import { z } from 'zod';
import { COMPUTER_SETTINGS, type ComputerPlugin } from '../computer/computer-settings.ts';
import { pngPathSchema } from '../config/webos-config.ts';

// It is written into shell scripts, where other characters have a meaning.
const feedSchema = z
  .string()
  .max(512)
  .regex(
    /^https:\/\/[\w.-]+(\/[\w.~-]+)+$/,
    'expected an https URL such as https://example.com/tv/latest.json',
  );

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

const linuxSettingsSchema = z
  .object({
    ...COMPUTER_SETTINGS,
    updates: feedSchema.optional(),
    steam: artworkSchema.optional(),
  })
  .strict();

/** The config plugin of the Linux app, whose props are its settings. */
export const LINUX_PLUGIN: ComputerPlugin<z.infer<typeof linuxSettingsSchema>> = {
  name: '@kromatv/react-native-webos/linux/plugin',
  file: fileURLToPath(new URL('../../dist/linux/plugin.js', import.meta.url)),
  system: 'Linux',
  schema: linuxSettingsSchema,
  hint: 'Fix app.json. Every field is described in docs/linux.md, under Settings.',
};
