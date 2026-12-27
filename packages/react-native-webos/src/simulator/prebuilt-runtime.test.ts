import { existsSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { fakeApp } from '../app/app.fixtures.ts';
import { recordingTask } from '../fakes.fixtures.ts';
import { downloadIfPublished, isPublished } from '../runtime/download.ts';
import {
  compileSimulatorRuntime,
  packSimulatorRuntime,
  readySimulatorRuntime,
  unpackSimulatorRuntime,
} from './prebuilt-runtime.ts';
import { requireToBuild } from './requirements.ts';
import { installRuntime, isRuntimeBuilt, packRuntime } from './runtimes.ts';
import { appRuntimeKey, buildSimulatorRuntime } from './simulator-runtime.ts';
import { systemName, thisSystem } from './system.ts';

const BASE = 'https://example.org/runtimes';
const FINGERPRINT = '0123456789ab';
const ARCHIVE = `react-native-webos-simulator-${systemName(thisSystem())}-${FINGERPRINT}.tar.gz`;
const HERE = { dir: '/dist', system: thisSystem() };
const onWait = () => undefined;

vi.mock('./requirements.ts', () => ({ requireToBuild: vi.fn() }));
vi.mock('./runtimes.ts', () => ({
  installRuntime: vi.fn(),
  isRuntimeBuilt: vi.fn(() => false),
  packRuntime: vi.fn(),
}));
vi.mock('./simulator-runtime.ts', async (importOriginal) => ({
  ...(await importOriginal<typeof import('./simulator-runtime.ts')>()),
  buildSimulatorRuntime: vi.fn(async () => 'ba9876543210'),
}));
vi.mock('./runtime-fingerprint.ts', () => ({ runtimeFingerprint: vi.fn(() => FINGERPRINT) }));
vi.mock('../runtime/download.ts', () => ({ downloadIfPublished: vi.fn(), isPublished: vi.fn() }));

let root: string;

function publishedApp() {
  return fakeApp(root, { simulatorRuntimes: BASE });
}

function hasBuilt(...keys: readonly string[]) {
  vi.mocked(isRuntimeBuilt).mockImplementation((key) => keys.includes(key));
}

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-webos-prebuilt-'));
  writeFileSync(join(root, 'package.json'), '{"name":"app"}');
  vi.stubEnv('RN_WEBOS_CACHE_DIR', join(root, 'cache'));
  hasBuilt();
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
  vi.clearAllMocks();
  vi.unstubAllEnvs();
});

describe('readySimulatorRuntime', () => {
  it('compiles the runtime of an app that publishes none', async () => {
    const ready = await readySimulatorRuntime(recordingTask(), fakeApp(root), onWait);

    expect(ready).toEqual({ key: 'ba9876543210', origin: 'built' });
    expect(downloadIfPublished).not.toHaveBeenCalled();
  });

  it('installs the runtime published for the app, and keeps no archive', async () => {
    const archive = join(root, 'cache', 'downloads', 'simulator', ARCHIVE);
    vi.mocked(downloadIfPublished).mockResolvedValue(true);

    const ready = await readySimulatorRuntime(recordingTask(), publishedApp(), onWait);

    expect(ready).toEqual({ key: FINGERPRINT, origin: 'downloaded' });
    expect(downloadIfPublished).toHaveBeenCalledWith(`${BASE}/${ARCHIVE}`, archive);
    expect(installRuntime).toHaveBeenCalledWith(expect.anything(), FINGERPRINT, archive);
    expect(existsSync(archive)).toBe(false);
    expect(buildSimulatorRuntime).not.toHaveBeenCalled();
  });

  it('runs the one it installed before without asking the network', async () => {
    hasBuilt(FINGERPRINT);

    const ready = await readySimulatorRuntime(recordingTask(), publishedApp(), onWait);

    expect(ready).toEqual({ key: FINGERPRINT, origin: 'installed' });
    expect(downloadIfPublished).not.toHaveBeenCalled();
  });

  it('keeps building an app that was built here', async () => {
    const app = publishedApp();
    hasBuilt(appRuntimeKey(app));

    const ready = await readySimulatorRuntime(recordingTask(), app, onWait);

    expect(ready.origin).toBe('built');
    expect(downloadIfPublished).not.toHaveBeenCalled();
  });

  it('compiles the runtime when nothing is published for it', async () => {
    vi.mocked(downloadIfPublished).mockResolvedValue(false);

    const ready = await readySimulatorRuntime(recordingTask(), publishedApp(), onWait);

    expect(ready.origin).toBe('built');
  });
});

describe('compileSimulatorRuntime', () => {
  it('compiles whatever is published, once this computer can', async () => {
    const ready = await compileSimulatorRuntime(recordingTask(), publishedApp(), onWait);

    expect(requireToBuild).toHaveBeenCalled();
    expect(ready).toEqual({ key: 'ba9876543210', origin: 'built' });
    expect(downloadIfPublished).not.toHaveBeenCalled();
  });
});

describe('packSimulatorRuntime', () => {
  it('compiles the runtime and writes the archive simulatorRuntimes serves', async () => {
    vi.mocked(isPublished).mockResolvedValue(false);

    const archive = await packSimulatorRuntime(recordingTask(), publishedApp(), HERE, onWait);

    expect(archive).toBe(`/dist/${ARCHIVE}`);
    expect(packRuntime).toHaveBeenCalledWith(
      expect.anything(),
      'ba9876543210',
      archive,
      HERE.system,
    );
  });

  it('compiles the runtime for Windows where it is asked to', async () => {
    const system = { platform: 'win32', arch: 'x64' } as const;
    vi.mocked(isPublished).mockResolvedValue(false);

    const archive = await packSimulatorRuntime(
      recordingTask(),
      publishedApp(),
      { dir: '/dist', system },
      onWait,
    );

    expect(archive).toBe(`/dist/react-native-webos-simulator-windows-x64-${FINGERPRINT}.tar.gz`);
    expect(vi.mocked(buildSimulatorRuntime).mock.lastCall?.[3]).toBe(system);
  });

  it('compiles nothing that is published already', async () => {
    vi.mocked(isPublished).mockResolvedValue(true);

    expect(await packSimulatorRuntime(recordingTask(), publishedApp(), HERE, onWait)).toBeNull();
    expect(buildSimulatorRuntime).not.toHaveBeenCalled();
  });

  it('writes the archive of an app that publishes none', async () => {
    const archive = await packSimulatorRuntime(recordingTask(), fakeApp(root), HERE, onWait);

    expect(archive).toBe(`/dist/${ARCHIVE}`);
    expect(isPublished).not.toHaveBeenCalled();
  });
});

describe('unpackSimulatorRuntime', () => {
  it('installs the runtime an archive of the app holds', async () => {
    const archive = join(root, ARCHIVE);
    writeFileSync(archive, '');

    const ready = await unpackSimulatorRuntime(recordingTask(), fakeApp(root), archive);

    expect(ready).toEqual({ key: FINGERPRINT, origin: 'unpacked' });
    expect(installRuntime).toHaveBeenCalledWith(expect.anything(), FINGERPRINT, archive);
  });

  it('installs an archive once', async () => {
    const archive = join(root, ARCHIVE);
    writeFileSync(archive, '');
    hasBuilt(FINGERPRINT);

    await unpackSimulatorRuntime(recordingTask(), fakeApp(root), archive);

    expect(installRuntime).not.toHaveBeenCalled();
  });

  it('refuses the archive of other native code, and says which one it takes', async () => {
    const archive = join(root, ARCHIVE.replace(FINGERPRINT, 'ba9876543210'));
    writeFileSync(archive, '');

    await expect(
      unpackSimulatorRuntime(recordingTask(), fakeApp(root), archive),
    ).rejects.toMatchObject({ message: expect.stringContaining(ARCHIVE) });
  });

  it('refuses an archive that does not exist', async () => {
    await expect(
      unpackSimulatorRuntime(recordingTask(), fakeApp(root), join(root, ARCHIVE)),
    ).rejects.toThrow('is not the runtime archive');
  });
});
