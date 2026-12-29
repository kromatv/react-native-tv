import { mkdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';

/** What Steam's `shortcuts.vdf` holds: Valve's binary KeyValues. */
export type KeyValues = { readonly [key: string]: string | number | KeyValues };

const END = Buffer.from([0x08]);

/** `entries` in Valve's binary KeyValues. */
export function binaryKeyValues(entries: KeyValues): Buffer {
  const parts = Object.entries(entries).map(([key, value]) => {
    const name = Buffer.from(`${key}\0`);
    if (typeof value === 'string') {
      return Buffer.concat([Buffer.from([0x01]), name, Buffer.from(`${value}\0`)]);
    }
    if (typeof value === 'number') {
      const number = Buffer.alloc(4);
      number.writeUInt32LE(value);
      return Buffer.concat([Buffer.from([0x02]), name, number]);
    }
    return Buffer.concat([Buffer.from([0x00]), name, binaryKeyValues(value), END]);
  });
  return Buffer.concat(parts);
}

/** A program that runs `body` with `sh`, at `dir`/`name`. */
export function writeProgram(dir: string, name: string, body: string): string {
  mkdirSync(dir, { recursive: true });
  const file = join(dir, name);
  writeFileSync(file, `#!/bin/sh\n${body}\n`, { mode: 0o755 });
  return file;
}

/** The library of a Steam account in the home directory `home`. */
export interface SteamAccount {
  readonly config: string;
  readonly layouts: string;
}

/**
 * Steam as the scripts see it: the folder of one account in `home`, and a
 * `steam` program in `programs` that puts `shortcut` in its library when it is
 * asked to add one.
 */
export function writeSteam(home: string, programs: string, shortcut: KeyValues): SteamAccount {
  const steam = join(home, '.local', 'share', 'Steam');
  const config = join(steam, 'userdata', '1234', 'config');
  mkdirSync(config, { recursive: true });
  const added = join(home, 'added.vdf');
  writeFileSync(added, Buffer.concat([binaryKeyValues({ shortcuts: { 0: shortcut } }), END]));
  writeProgram(
    programs,
    'steam',
    `echo "$1" >> "${home}/asked"\ncp "${added}" "${config}/shortcuts.vdf"`,
  );
  const layouts = join(
    steam,
    'steamapps/common/Steam Controller Configs/1234/config/configset_controller_neptune.vdf',
  );
  return { config, layouts };
}
