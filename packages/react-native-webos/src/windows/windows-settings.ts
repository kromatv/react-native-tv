import { fileURLToPath } from 'node:url';
import { z } from 'zod';
import { COMPUTER_SETTINGS, type ComputerPlugin } from '../computer/computer-settings.ts';

const pixels = z.number().int().min(320).max(7680);

const windowSchema = z
  .object({ width: pixels, height: pixels, minWidth: pixels, minHeight: pixels })
  .partial()
  .strict();

/** The size of an app's window, before its user changes it. */
export type WindowSettings = z.infer<typeof windowSchema>;

const windowsSettingsSchema = z
  .object({ ...COMPUTER_SETTINGS, window: windowSchema.optional() })
  .strict();

/** The config plugin of the Windows app, whose props are its settings. */
export const WINDOWS_PLUGIN: ComputerPlugin<z.infer<typeof windowsSettingsSchema>> = {
  name: '@kromatv/react-native-webos/windows/plugin',
  file: fileURLToPath(new URL('../../dist/windows/plugin.js', import.meta.url)),
  system: 'Windows',
  schema: windowsSettingsSchema,
  hint: 'Fix app.json. Every field is described in docs/windows.md, under Settings.',
};
