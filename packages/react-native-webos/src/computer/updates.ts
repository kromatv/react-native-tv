import { z } from 'zod';
import { FixableError } from '../errors.ts';
import type { UpdatesConfig } from '../package/runtime-config.ts';
import { feedSchema } from './computer-settings.ts';

const SEMANTIC_VERSION = /^\d+\.\d+\.\d+(-[0-9A-Za-z-]+(\.[0-9A-Za-z-]+)*)?(\+[0-9A-Za-z.-]+)?$/;

/** The `updates` setting of an app that updates itself. */
export const updatesSchema = z
  .object({
    feed: feedSchema,
    publicKey: z
      .string()
      .regex(
        /^RW[A-Za-z0-9+/]{54}$/,
        'expected an Ed25519 key, the last line of the .pub file `minisign -G -E` wrote',
      ),
  })
  .strict();

/**
 * Where version `version` of an app finds its updates. Throws a
 * {@link FixableError} for a version no other can be compared with.
 */
export function updatesConfig(
  asked: z.infer<typeof updatesSchema> | undefined,
  version: string,
  hint: string,
): UpdatesConfig | undefined {
  if (asked === undefined) return undefined;
  if (SEMANTIC_VERSION.test(version)) return { ...asked, version };
  throw new FixableError(
    `An app that updates itself needs a version such as 1.2.3 or 1.2.3-beta.4, not ${version}`,
    hint,
  );
}
