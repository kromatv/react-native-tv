import { mkdtempSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { computerRuntimeSteps } from '../computer/computer-runtime.ts';
import { captureProcessOutput } from '../fakes.fixtures.ts';
import { buildRuntimeCommand, packageCommand, runCommand } from './commands.ts';
import { fakeLinuxApp } from './linux-app.fixtures.ts';
import { loadLinuxProject } from './linux-project.ts';
import { linuxAppSteps, linuxPackageSteps } from './package-steps.ts';
import { writeProgram } from './steam.fixtures.ts';

vi.mock('./linux-project.ts', async (original) => ({
  ...(await original<typeof import('./linux-project.ts')>()),
  loadLinuxProject: vi.fn(),
}));
vi.mock('../computer/computer-runtime.ts', () => ({ computerRuntimeSteps: vi.fn() }));
vi.mock('./package-steps.ts', () => ({ linuxAppSteps: vi.fn(), linuxPackageSteps: vi.fn() }));

let root: string;

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-linux-commands-'));
  vi.mocked(loadLinuxProject).mockReturnValue(fakeLinuxApp(root));
  vi.mocked(linuxAppSteps).mockResolvedValue(root);
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
  vi.restoreAllMocks();
});

describe('rn-linux build-runtime', () => {
  it('compiles the runtime of the project it is given and says where it is', async () => {
    const output = captureProcessOutput();
    vi.mocked(computerRuntimeSteps).mockResolvedValue('/cache/react-native-webos');

    await buildRuntimeCommand.run(['--project', 'app'], { cwd: root });

    expect(loadLinuxProject).toHaveBeenCalledWith(join(root, 'app'));
    expect(output.stdout()).toContain('/cache/react-native-webos');
  });
});

describe('rn-linux package', () => {
  it('builds the app of the project it is given and says where the file is', async () => {
    const output = captureProcessOutput();
    vi.mocked(linuxPackageSteps).mockResolvedValue(join(root, 'linux', 'Demo.AppImage'));

    await packageCommand.run(['--project', 'app'], { cwd: root });

    expect(loadLinuxProject).toHaveBeenCalledWith(join(root, 'app'), undefined);
    expect(output.stdout()).toContain('linux/Demo.AppImage');
  });
});

describe.skipIf(process.platform === 'win32')('rn-linux run', () => {
  it('starts the app it built and ends with it', async () => {
    captureProcessOutput();
    writeProgram(root, 'AppRun', 'exit 0');

    await expect(runCommand.run([], { cwd: root })).resolves.toBeUndefined();
  });

  it('fails with the code the app ended with', async () => {
    captureProcessOutput();
    writeProgram(root, 'AppRun', 'exit 3');

    await expect(runCommand.run([], { cwd: root })).rejects.toThrow('code 3');
  });
});
