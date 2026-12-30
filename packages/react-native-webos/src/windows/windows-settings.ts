import { fileURLToPath } from 'node:url';
import { z } from 'zod';
import {
  COMPUTER_SETTINGS,
  feedSchema,
  type ComputerPlugin,
} from '../computer/computer-settings.ts';

const updatesSchema = z
  .object({
    feed: feedSchema,
    publicKey: z
      .string()
      .regex(/^RW[A-Za-z0-9+/]{54}$/, 'expected the last line of the .pub file minisign wrote'),
  })
  .strict();

const windowsSettingsSchema = z
  .object({
    ...COMPUTER_SETTINGS,
    updates: updatesSchema.optional(),
    replaces: z
      .string()
      .regex(/^[^"\\$]+$/, 'expected the name of a key in the registry')
      .optional(),
  })
  .strict();

/** The config plugin of the Windows app, whose props are its settings. */
export const WINDOWS_PLUGIN: ComputerPlugin<z.infer<typeof windowsSettingsSchema>> = {
  name: '@kromatv/react-native-webos/windows/plugin',
  file: fileURLToPath(new URL('../../dist/windows/plugin.js', import.meta.url)),
  system: 'Windows',
  schema: windowsSettingsSchema,
  hint: 'Fix app.json. Every field is described in docs/windows.md, under Settings.',
};
