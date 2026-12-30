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
import { stageWindowsApp } from './app-dir.ts';
import { writeInstaller } from './installer.ts';
import { writePackageFile } from './package-file.ts';
import { windowsPackageSteps } from './package-steps.ts';
import { fakeInputs, fakeWindowsApp } from './windows-app.fixtures.ts';

vi.mock('../bundle/bundle-app.ts', () => ({ bundleApp: vi.fn() }));
vi.mock('../computer/computer-runtime.ts', () => ({ computerRuntimeSteps: vi.fn() }));
vi.mock('../computer/mpv.ts', () => ({ ensureLibmpv: vi.fn() }));
vi.mock('../dependencies/react-native-copies.ts', () => ({
  singleReactNativeIssue: vi.fn(() => null),
}));
vi.mock('../metro/metro-platforms.ts', () => ({ platformMetroIssue: vi.fn(() => null) }));
vi.mock('../runtime/ca-bundle.ts', () => ({ ensureCaBundle: vi.fn() }));
vi.mock('../runtime/icu-data.ts', () => ({ ensureIcuData: vi.fn() }));
vi.mock('./app-dir.ts', () => ({ stageWindowsApp: vi.fn(async () => {}) }));
vi.mock('./installer.ts', () => ({ writeInstaller: vi.fn() }));
vi.mock('./package-file.ts', () => ({ writePackageFile: vi.fn() }));
vi.mock('./requirements.ts', () => ({ requireWindowsBuild: vi.fn() }));

const INSTALLER = 'Demo-TV-1.2.3-x64-setup.exe';
const PACKAGE = 'Demo-TV-1.2.3-x64.msi';
let root: string;

const reporter = () =>
  new Reporter({ verbose: false, out: capturedOutput(), env: { NO_COLOR: '1' } });

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-windows-steps-'));
  const inputs = fakeInputs(root);
  vi.mocked(bundleApp).mockResolvedValue(inputs.bundle);
  vi.mocked(ensureCaBundle).mockResolvedValue(inputs.caBundle);
  vi.mocked(ensureIcuData).mockResolvedValue(inputs.icuData);
  vi.mocked(ensureLibmpv).mockResolvedValue(inputs.mpv);
  vi.mocked(computerRuntimeSteps).mockResolvedValue(inputs.runtime);
  vi.mocked(writeInstaller).mockImplementation(async (_task, _inputs, target) =>
    writeFileSync(target, 'installer'),
  );
  vi.mocked(writePackageFile).mockImplementation(async (_task, _inputs, target) =>
    writeFileSync(target, 'package'),
  );
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
  vi.clearAllMocks();
});

describe('windowsPackageSteps', () => {
  it('writes the installer alone to windows/release', async () => {
    const app = fakeWindowsApp(root);

    const files = await windowsPackageSteps(reporter(), app);

    const release = join(app.windowsDir, 'release');
    expect(files).toEqual([join(release, INSTALLER)]);
    expect(readdirSync(release)).toEqual([INSTALLER]);
  });

  it('writes a package beside it for an app that asks for one', async () => {
    const msi = { upgradeCode: '6F0B1C52-3A7E-4D0C-9B1F-2D5E8A7C4410' };

    const files = await windowsPackageSteps(reporter(), fakeWindowsApp(root, { msi }));

    const release = join(root, 'windows', 'release');
    expect(files).toEqual([join(release, INSTALLER), join(release, PACKAGE)]);
  });

  it('compiles the icon and names of the app into its executable', async () => {
    const app = fakeWindowsApp(root);

    await windowsPackageSteps(reporter(), app);

    const script = join(app.windowsDir, 'build', 'resources', 'app.rc');
    expect(computerRuntimeSteps).toHaveBeenCalledWith(expect.anything(), app, {
      target: 'windows',
      definitions: { RN_WEBOS_APP_RESOURCES: script },
    });
  });

  it('stops before the long build when Metro does not know the platform', async () => {
    const issue = new FixableError('Metro does not know windows', 'Wrap the config');
    vi.mocked(platformMetroIssue).mockReturnValueOnce(issue);

    await expect(windowsPackageSteps(reporter(), fakeWindowsApp(root))).rejects.toBe(issue);

    expect(computerRuntimeSteps).not.toHaveBeenCalled();
    expect(stageWindowsApp).not.toHaveBeenCalled();
  });
});
