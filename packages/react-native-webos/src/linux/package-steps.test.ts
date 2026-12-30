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
import { writeAppImage } from './app-image.ts';
import { fakeInputs, fakeLinuxApp } from './linux-app.fixtures.ts';
import { linuxPackageSteps } from './package-steps.ts';

vi.mock('../bundle/bundle-app.ts', () => ({ bundleApp: vi.fn() }));
vi.mock('../dependencies/react-native-copies.ts', () => ({
  singleReactNativeIssue: vi.fn(() => null),
}));
vi.mock('../metro/metro-platforms.ts', () => ({ platformMetroIssue: vi.fn(() => null) }));
vi.mock('../package/app-config-file.ts', () => ({ writeAppConfig: vi.fn(async () => {}) }));
vi.mock('../package/strip-executable.ts', () => ({ stripExecutable: vi.fn() }));
vi.mock('../runtime/ca-bundle.ts', () => ({ ensureCaBundle: vi.fn() }));
vi.mock('../runtime/icu-data.ts', () => ({ ensureIcuData: vi.fn() }));
vi.mock('./app-image.ts', () => ({ writeAppImage: vi.fn() }));
vi.mock('../computer/computer-runtime.ts', () => ({ computerRuntimeSteps: vi.fn() }));
vi.mock('../computer/mpv.ts', async (original) => ({
  ...(await original<typeof import('../computer/mpv.ts')>()),
  ensureLibmpv: vi.fn(),
}));
vi.mock('./requirements.ts', () => ({ requireLinuxBuild: vi.fn() }));

const UPDATES = 'https://example.com/tv/latest.json';
let root: string;

const reporter = () =>
  new Reporter({ verbose: false, out: capturedOutput(), env: { NO_COLOR: '1' } });

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-linux-steps-'));
  const inputs = fakeInputs(root);
  vi.mocked(bundleApp).mockResolvedValue(inputs.bundle);
  vi.mocked(ensureCaBundle).mockResolvedValue(inputs.caBundle);
  vi.mocked(ensureIcuData).mockResolvedValue(inputs.icuData);
  vi.mocked(ensureLibmpv).mockResolvedValue(inputs.mpv);
  vi.mocked(computerRuntimeSteps).mockResolvedValue(inputs.runtime);
  vi.mocked(writeAppImage).mockImplementation(async (_task, _dir, target) =>
    writeFileSync(target, 'app'),
  );
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
  vi.clearAllMocks();
});

describe('linuxPackageSteps', () => {
  it('writes the app and all its feed serves to linux/release', async () => {
    const app = fakeLinuxApp(root, { updates: UPDATES });

    const file = await linuxPackageSteps(reporter(), app);

    expect(file).toBe(join(app.linuxDir, 'release', 'Demo-TV-1.2.3-x86_64.AppImage'));
    expect(readdirSync(join(app.linuxDir, 'release')).sort()).toEqual([
      'Demo-TV-1.2.3-x86_64.AppImage',
      'install-Demo-TV.sh',
      'latest.json',
    ]);
  });

  it('writes the app alone when it has no feed', async () => {
    const app = fakeLinuxApp(root);

    await linuxPackageSteps(reporter(), app);

    expect(readdirSync(join(app.linuxDir, 'release'))).toEqual(['Demo-TV-1.2.3-x86_64.AppImage']);
  });

  it('stops before the long build when Metro does not know the platform', async () => {
    const issue = new FixableError('Metro does not know linux', 'Wrap the config');
    vi.mocked(platformMetroIssue).mockReturnValueOnce(issue);

    await expect(linuxPackageSteps(reporter(), fakeLinuxApp(root))).rejects.toBe(issue);

    expect(computerRuntimeSteps).not.toHaveBeenCalled();
  });
});
