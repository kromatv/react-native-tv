import { fileURLToPath } from 'node:url';
import { z } from 'zod';
import { COMPUTER_SETTINGS, type ComputerPlugin } from '../computer/computer-settings.ts';
import { updatesSchema } from '../computer/updates.ts';

// Windows knows every version of a package by it.
const upgradeCodeSchema = z
  .string()
  .regex(
    /^[\dA-F]{8}(-[\dA-F]{4}){3}-[\dA-F]{12}$/,
    'expected a GUID in capital letters, one that never changes',
  );

const windowsSettingsSchema = z
  .object({
    ...COMPUTER_SETTINGS,
    updates: updatesSchema.optional(),
    replaces: z
      .string()
      .regex(/^[^"\\$]+$/, 'expected the name of a key in the registry')
      .optional(),
    msi: z.object({ upgradeCode: upgradeCodeSchema }).strict().optional(),
  })
  .strict();

/** What a Windows Installer package is written with. */
export type MsiSettings = NonNullable<z.infer<typeof windowsSettingsSchema>['msi']>;

/** The config plugin of the Windows app, whose props are its settings. */
export const WINDOWS_PLUGIN: ComputerPlugin<z.infer<typeof windowsSettingsSchema>> = {
  name: '@kromatv/react-native-webos/windows/plugin',
  file: fileURLToPath(new URL('../../dist/windows/plugin.js', import.meta.url)),
  system: 'Windows',
  schema: windowsSettingsSchema,
  hint: 'Fix app.json. Every field is described in docs/windows.md, under Settings.',
};
