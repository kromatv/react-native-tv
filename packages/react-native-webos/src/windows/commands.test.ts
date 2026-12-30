import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { captureProcessOutput } from '../fakes.fixtures.ts';
import { buildRuntimeCommand, packageCommand } from './commands.ts';
import { windowsPackageSteps, windowsRuntimeSteps } from './package-steps.ts';
import { loadWindowsProject } from './windows-project.ts';

vi.mock('./windows-project.ts', () => ({ loadWindowsProject: vi.fn() }));
vi.mock('./package-steps.ts', () => ({
  windowsPackageSteps: vi.fn(),
  windowsRuntimeSteps: vi.fn(),
}));

const CWD = '/work';
let output: ReturnType<typeof captureProcessOutput>;

beforeEach(() => {
  output = captureProcessOutput();
});

afterEach(() => {
  vi.restoreAllMocks();
});

describe('rn-windows build-runtime', () => {
  it('compiles the executable of the project it is given and says where it is', async () => {
    const resources = { script: '/app.rc', icon: '/app.ico' };
    vi.mocked(windowsRuntimeSteps).mockResolvedValue({ runtime: '/cache/app.exe', resources });

    await buildRuntimeCommand.run(['--project', 'app'], { cwd: CWD });

    expect(loadWindowsProject).toHaveBeenCalledWith(join(CWD, 'app'));
    expect(output.stdout()).toContain('/cache/app.exe');
  });
});

describe('rn-windows package', () => {
  it('builds the app of the project it is given and says where the installer is', async () => {
    vi.mocked(windowsPackageSteps).mockResolvedValue([
      join(CWD, 'windows', 'Demo-setup.exe'),
      join(CWD, 'windows', 'Demo.msi'),
    ]);

    await packageCommand.run(['--project', 'app'], { cwd: CWD });

    expect(loadWindowsProject).toHaveBeenCalledWith(join(CWD, 'app'), undefined);
    expect(output.stdout()).toContain('windows/Demo-setup.exe');
    expect(output.stdout()).toContain('windows/Demo.msi');
  });
});
