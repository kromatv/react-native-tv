import { chmodSync, mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { vi } from 'vitest';
import { RUNTIME_CONFIG_FILE } from '../package/runtime-config.ts';
import { simulatorInstance, type SimulatorInstance } from './instance.ts';
import { instanceFiles, launcherIn, licensesIn, runtimeDir } from './paths.ts';
import { stopApp } from './start-app.ts';

/** The runtime {@link fakeSimulator} holds. */
export const FAKE_RUNTIME = '0123456789ab';

const RUNTIME = `#!/bin/sh
echo "launched with $*"
env | grep '^RN_TIZEN_' | sort
[ -n "$FAIL_AS_IT_STARTS" ] && exit 3
mkfifo "$2"
exec 3<>"$2"
while read -r line <&3; do
  echo "$line"
  case "$line" in "screenshot "*) echo png > "\${line#screenshot }" ;; esac
done
`;

/** A simulator home of a test's own, whose runtime prints what it is started with and sent. */
export interface FakeSimulator {
  readonly home: string;
  readonly instance: SimulatorInstance;
  /** Puts a runtime build under `key`. */
  build(key: string): void;
  /** Stages an app in `instance` on the runtime `key`. */
  stage(instance: SimulatorInstance, key: string): void;
  remove(): Promise<void>;
}

/** Points the simulator at a new directory, with an app staged in the instance `ts`. */
export function fakeSimulator(): FakeSimulator {
  const home = mkdtempSync(join(tmpdir(), 'rn-tizen-home-'));
  vi.stubEnv('RN_TIZEN_SIMULATOR_HOME', home);
  const instance = simulatorInstance('ts');
  const simulator: FakeSimulator = {
    home,
    instance,
    build(key) {
      const launcher = launcherIn(runtimeDir(key));
      mkdirSync(dirname(launcher), { recursive: true });
      writeFileSync(launcher, RUNTIME);
      chmodSync(launcher, 0o755);
      mkdirSync(licensesIn(runtimeDir(key)));
      writeFileSync(join(licensesIn(runtimeDir(key)), 'COPYING'), 'Evas is free');
    },
    stage({ name }, key) {
      const files = instanceFiles(name);
      mkdirSync(files.app, { recursive: true });
      writeFileSync(join(files.app, RUNTIME_CONFIG_FILE), '{}');
      writeFileSync(files.runtime, `${key}\n`);
    },
    async remove() {
      await stopApp(instance);
      rmSync(home, { recursive: true, force: true });
    },
  };
  simulator.build(FAKE_RUNTIME);
  simulator.stage(instance, FAKE_RUNTIME);
  return simulator;
}
