import { existsSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { fakeApp } from '../app/app.fixtures.ts';
import { recordingTask } from '../fakes.fixtures.ts';
import { downloadIfPublished, isPublished } from '../runtime/download.ts';
import { guestRun } from './guest.ts';
import {
  compileSimulatorRuntime,
  packSimulatorRuntime,
  readySimulatorRuntime,
} from './prebuilt-runtime.ts';
import { appRuntimeKey, buildSimulatorRuntime } from './simulator-runtime.ts';

const BASE = 'https://example.org/runtimes';
const FINGERPRINT = '0123456789ab';
const ARCHIVE = `react-native-tizen-simulator-linux-${process.arch}-${FINGERPRINT}.tar.gz`;
const onWait = () => undefined;

vi.mock('./guest.ts', async (importOriginal) => ({
  ...(await importOriginal<typeof import('./guest.ts')>()),
  guestRun: vi.fn(),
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

function guestHasBuilt(...keys: readonly string[]) {
  const runtimes = keys.map((key) => ({ key, built: true }));
  vi.mocked(guestRun).mockImplementation(async (_task, command) =>
    command.some((word) => word.endsWith('status.sh'))
      ? JSON.stringify({ runtimes, instances: [] })
      : '',
  );
}

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-tizen-prebuilt-'));
  writeFileSync(join(root, 'package.json'), '{"name":"app"}');
  vi.stubEnv('RN_TIZEN_CACHE_DIR', join(root, 'cache'));
  guestHasBuilt();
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
    expect(guestRun).toHaveBeenLastCalledWith(expect.anything(), [
      'bash',
      expect.stringMatching(/guest\/install-runtime\.sh$/),
      FINGERPRINT,
      archive,
    ]);
    expect(existsSync(archive)).toBe(false);
    expect(buildSimulatorRuntime).not.toHaveBeenCalled();
  });

  it('runs the one it installed before without asking the network', async () => {
    guestHasBuilt(FINGERPRINT);

    const ready = await readySimulatorRuntime(recordingTask(), publishedApp(), onWait);

    expect(ready).toEqual({ key: FINGERPRINT, origin: 'installed' });
    expect(downloadIfPublished).not.toHaveBeenCalled();
  });

  it('keeps building an app that was built here', async () => {
    const app = publishedApp();
    guestHasBuilt(appRuntimeKey(app));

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
  it('compiles whatever is published', async () => {
    const ready = await compileSimulatorRuntime(recordingTask(), publishedApp(), onWait);

    expect(ready).toEqual({ key: 'ba9876543210', origin: 'built' });
    expect(downloadIfPublished).not.toHaveBeenCalled();
  });
});

describe('packSimulatorRuntime', () => {
  it('compiles the runtime and writes the archive simulatorRuntimes serves', async () => {
    vi.mocked(isPublished).mockResolvedValue(false);

    const archive = await packSimulatorRuntime(recordingTask(), publishedApp(), '/dist', onWait);

    expect(archive).toBe(`/dist/${ARCHIVE}`);
    expect(guestRun).toHaveBeenLastCalledWith(expect.anything(), [
      'bash',
      expect.stringMatching(/guest\/pack-runtime\.sh$/),
      'ba9876543210',
      archive,
    ]);
  });

  it('compiles nothing that is published already', async () => {
    vi.mocked(isPublished).mockResolvedValue(true);

    expect(await packSimulatorRuntime(recordingTask(), publishedApp(), '/dist', onWait)).toBeNull();
    expect(buildSimulatorRuntime).not.toHaveBeenCalled();
  });

  it('needs to know where the archives go', async () => {
    await expect(
      packSimulatorRuntime(recordingTask(), fakeApp(root), '/dist', onWait),
    ).rejects.toMatchObject({ hint: expect.stringContaining('simulatorRuntimes') });
  });
});
