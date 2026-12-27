import { z } from 'zod';
import { UsageError } from '../cli/command.ts';

/** The instance an action drives when neither `--instance` nor the environment names one. */
export const DEFAULT_INSTANCE = 'default';

/** The environment variable that names the instance, so an agent sets it once. */
export const INSTANCE_ENV = 'RN_WEBOS_SIMULATOR_INSTANCE';

/** What a name may hold: it becomes a directory. */
export const INSTANCE_NAME = /^[a-z0-9][a-z0-9_-]{0,31}$/;

const SLOT_COUNT = 1000;
// The Samsung simulator, react-native-tizen's, takes ports 40000 to 42999:
// both run beside each other on one computer.
const FIRST_LOG_PORT = 44000;

const nameSchema = z.string().regex(INSTANCE_NAME);

/**
 * One app on its own screen. The port its logs come in on is made from the
 * name, so each agent finds the same one again.
 */
export interface SimulatorInstance {
  readonly name: string;
  readonly logPort: number;
}

function fnv1a(text: string): number {
  let hash = 0x811c9dc5;
  for (const byte of new TextEncoder().encode(text)) {
    hash = Math.imul(hash ^ byte, 0x01000193) >>> 0;
  }
  return hash;
}

function slotOf(name: string): number {
  if (name === DEFAULT_INSTANCE) return 0;
  return 1 + (fnv1a(name) % (SLOT_COUNT - 1));
}

/** The instance called `name`, with the port it owns. */
export function simulatorInstance(name: string): SimulatorInstance {
  return { name, logPort: FIRST_LOG_PORT + slotOf(name) };
}

function requestedName(flag: string | undefined, env: NodeJS.ProcessEnv): [string, string] {
  if (flag !== undefined) return [flag, '--instance'];
  const fromEnv = env[INSTANCE_ENV];
  if (fromEnv !== undefined && fromEnv !== '') return [fromEnv, INSTANCE_ENV];
  return [DEFAULT_INSTANCE, INSTANCE_ENV];
}

/** The instance `--instance` names, else the environment's, else {@link DEFAULT_INSTANCE}. */
export function chooseInstance(
  flag: string | undefined,
  env: NodeJS.ProcessEnv,
): SimulatorInstance {
  const [name, source] = requestedName(flag, env);
  if (!nameSchema.safeParse(name).success) {
    throw new UsageError(
      `${source} must be 1 to 32 lowercase letters, digits, - or _, starting with a letter or digit: got ${name}`,
      'simulator',
    );
  }
  return simulatorInstance(name);
}

/** `rn-webos simulator <action>` as the user types it for `instance`. */
export function simulatorCommandLine(action: string, instance: string): string {
  const flag = instance === DEFAULT_INSTANCE ? '' : ` --instance ${instance}`;
  return `rn-webos simulator ${action}${flag}`;
}
