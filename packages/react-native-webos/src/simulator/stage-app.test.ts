import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { fakeApp } from '../app/app.fixtures.ts';
import { simulatorInstance } from './instance.ts';
import { instanceFiles } from './paths.ts';
import { stagedRuntime } from './runtimes.ts';
import { fakeSimulator, type FakeSimulator } from './simulator.fixtures.ts';
import { stageApp } from './stage-app.ts';

vi.mock('../package/app-config-file.ts', () => ({ writeAppConfig: vi.fn() }));

const KEY = 'aaaaaaaaaaaa';

let simulator: FakeSimulator;

function file(name: string): string {
  const path = join(simulator.home, name);
  writeFileSync(path, name);
  return path;
}

beforeEach(() => {
  simulator = fakeSimulator();
});

afterEach(async () => {
  await simulator.remove();
  vi.unstubAllEnvs();
});

describe('stageApp', () => {
  it("lays the app out as a TV package's res directory, in the place of the one before", async () => {
    const { instance, home } = simulator;
    const files = instanceFiles(instance.name);
    writeFileSync(join(files.app, 'from-before'), '');
    mkdirSync(join(home, 'assets'));
    file('assets/logo.png');
    const runtime = { key: KEY, icuData: file('icudt77l.dat'), caBundle: file('roots.pem') };

    await stageApp(
      instance,
      fakeApp(home),
      { bytecode: file('index.hbc'), assetsDir: join(home, 'assets') },
      { host: '127.0.0.1', port: instance.logPort },
      runtime,
    );

    expect(readdirSync(files.app, { recursive: true }).sort()).toEqual([
      'assets',
      'assets/logo.png',
      'cacert.pem',
      'icudt77l.dat',
      'index.webos.hbc',
      'react-native-webos.json',
    ]);
    expect(readFileSync(join(files.app, 'react-native-webos.json'), 'utf8')).toContain(
      `${instance.logPort}`,
    );
    expect(stagedRuntime(files)).toBe(KEY);
  });

  it('stages in a new instance an app without assets', async () => {
    const instance = simulatorInstance('new');
    const runtime = { key: KEY, icuData: file('icudt77l.dat'), caBundle: file('roots.pem') };

    await stageApp(
      instance,
      fakeApp(simulator.home),
      { bytecode: file('index.hbc'), assetsDir: join(simulator.home, 'missing') },
      { host: '127.0.0.1', port: 41000 },
      runtime,
    );

    expect(existsSync(join(instanceFiles('new').app, 'assets'))).toBe(false);
  });
});
