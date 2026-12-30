import { fileURLToPath } from 'node:url';
import { z } from 'zod';
import { COMPUTER_SETTINGS, type ComputerPlugin } from '../computer/computer-settings.ts';
import { updatesSchema } from '../computer/updates.ts';
import type { PropertyListValue } from './property-list.ts';

const propertyListValueSchema: z.ZodType<PropertyListValue> = z.lazy(() =>
  z.union([
    z.string(),
    z.number(),
    z.boolean(),
    z.array(propertyListValueSchema),
    z.record(z.string(), propertyListValueSchema),
  ]),
);

const macosSettingsSchema = z
  .object({
    ...COMPUTER_SETTINGS,
    updates: updatesSchema.optional(),
    infoPlist: z.record(z.string(), propertyListValueSchema).optional(),
  })
  .strict();

/** The config plugin of the Mac app, whose props are its settings. */
export const MACOS_PLUGIN: ComputerPlugin<z.infer<typeof macosSettingsSchema>> = {
  name: '@kromatv/react-native-webos/macos/plugin',
  file: fileURLToPath(new URL('../../dist/macos/plugin.js', import.meta.url)),
  system: 'macOS',
  schema: macosSettingsSchema,
  hint: 'Fix app.json. Every field is described in docs/macos.md, under Settings.',
};
