import { mkdtempSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { bundleApp } from '../bundle/bundle-app.ts';
import { Reporter } from '../cli/reporter.ts';
import { computerRuntimeSteps } from '../computer/computer-runtime.ts';
import { ensureLibmpv } from '../computer/mpv.ts';
import { FixableError } from '../errors.ts';
import { capturedOutput } from '../fakes.fixtures.ts';
import { platformMetroIssue } from '../metro/metro-platforms.ts';
import { ensureCaBundle } from '../runtime/ca-bundle.ts';
import { ensureIcuData } from '../runtime/icu-data.ts';
import { stageMacosApp } from './app-bundle.ts';
import { writeDiskImage } from './disk-image.ts';
import { fakeInputs, fakeMacosApp } from './macos-app.fixtures.ts';
import { macosPackageSteps } from './package-steps.ts';

vi.mock('../bundle/bundle-app.ts', () => ({ bundleApp: vi.fn() }));
vi.mock('../computer/computer-runtime.ts', () => ({ computerRuntimeSteps: vi.fn() }));
vi.mock('../computer/mpv.ts', () => ({ ensureLibmpv: vi.fn() }));
vi.mock('../dependencies/react-native-copies.ts', () => ({
  singleReactNativeIssue: vi.fn(() => null),
}));
vi.mock('../metro/metro-platforms.ts', () => ({ platformMetroIssue: vi.fn(() => null) }));
vi.mock('../runtime/ca-bundle.ts', () => ({ ensureCaBundle: vi.fn() }));
vi.mock('../runtime/icu-data.ts', () => ({ ensureIcuData: vi.fn() }));
vi.mock('./app-bundle.ts', () => ({ stageMacosApp: vi.fn(async () => {}) }));
vi.mock('./disk-image.ts', () => ({ writeDiskImage: vi.fn() }));
vi.mock('./requirements.ts', () => ({ requireMacosBuild: vi.fn() }));

const DISK_IMAGE = 'Demo-TV-1.2.3-beta.4-arm64.dmg';
let root: string;

const reporter = () =>
  new Reporter({ verbose: false, out: capturedOutput(), env: { NO_COLOR: '1' } });

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-macos-steps-'));
  const inputs = fakeInputs(root);
  vi.mocked(bundleApp).mockResolvedValue(inputs.bundle);
  vi.mocked(ensureCaBundle).mockResolvedValue(inputs.caBundle);
  vi.mocked(ensureIcuData).mockResolvedValue(inputs.icuData);
  vi.mocked(ensureLibmpv).mockResolvedValue(inputs.mpv);
  vi.mocked(computerRuntimeSteps).mockResolvedValue(inputs.runtime);
  vi.mocked(writeDiskImage).mockImplementation(async (_task, _inputs, target) =>
    writeFileSync(target, 'image'),
  );
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
  vi.clearAllMocks();
});

describe('macosPackageSteps', () => {
  it('writes the app and its disk image to macos/release', async () => {
    const app = fakeMacosApp(root);

    const built = await macosPackageSteps(reporter(), app);

    const release = join(app.macosDir, 'release');
    expect(built).toEqual({
      bundle: join(release, 'Demo TV.app'),
      diskImage: join(release, DISK_IMAGE),
    });
    expect(vi.mocked(stageMacosApp).mock.lastCall?.[2]).toBe(built.bundle);
    expect(readdirSync(release)).toEqual([DISK_IMAGE]);
  });

  it('stops before the long build when Metro does not know the platform', async () => {
    const issue = new FixableError('Metro does not know macos', 'Wrap the config');
    vi.mocked(platformMetroIssue).mockReturnValueOnce(issue);

    await expect(macosPackageSteps(reporter(), fakeMacosApp(root))).rejects.toBe(issue);

    expect(computerRuntimeSteps).not.toHaveBeenCalled();
    expect(stageMacosApp).not.toHaveBeenCalled();
  });
});
