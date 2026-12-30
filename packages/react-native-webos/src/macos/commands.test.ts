import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { captureProcessOutput } from '../fakes.fixtures.ts';
import { buildRuntimeCommand, packageCommand } from './commands.ts';
import { loadMacosProject } from './macos-project.ts';
import { macosPackageSteps, macosRuntimeSteps } from './package-steps.ts';

vi.mock('./macos-project.ts', () => ({ loadMacosProject: vi.fn() }));
vi.mock('./package-steps.ts', () => ({ macosPackageSteps: vi.fn(), macosRuntimeSteps: vi.fn() }));

const CWD = '/work';
let output: ReturnType<typeof captureProcessOutput>;

beforeEach(() => {
  output = captureProcessOutput();
});

afterEach(() => {
  vi.restoreAllMocks();
});

describe('rn-macos build-runtime', () => {
  it('compiles the executable of the project it is given and says where it is', async () => {
    vi.mocked(macosRuntimeSteps).mockResolvedValue('/cache/app');

    await buildRuntimeCommand.run(['--project', 'app'], { cwd: CWD });

    expect(loadMacosProject).toHaveBeenCalledWith(join(CWD, 'app'));
    expect(output.stdout()).toContain('/cache/app');
  });
});

describe('rn-macos package', () => {
  it('builds the app of the project it is given and says where both files are', async () => {
    const release = join(CWD, 'macos', 'release');
    vi.mocked(macosPackageSteps).mockResolvedValue({
      bundle: join(release, 'Demo.app'),
      diskImage: join(release, 'Demo.dmg'),
    });

    await packageCommand.run(['--project', 'app'], { cwd: CWD });

    expect(loadMacosProject).toHaveBeenCalledWith(join(CWD, 'app'), undefined);
    expect(output.stdout()).toContain('macos/release/Demo.app');
    expect(output.stdout()).toContain('macos/release/Demo.dmg');
  });
});
