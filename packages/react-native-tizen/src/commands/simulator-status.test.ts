import { afterEach, describe, expect, it, vi } from 'vitest';
import { Reporter } from '../cli/reporter.ts';
import { capturedOutput } from '../fakes.fixtures.ts';
import { simulatorInstance } from '../simulator/instance.ts';
import { readSimulatorStatus } from '../simulator/simulator-status.ts';
import { printSimulatorStatus } from './simulator-status.ts';

vi.mock('../simulator/simulator-status.ts', async (importOriginal) => ({
  ...(await importOriginal<typeof import('../simulator/simulator-status.ts')>()),
  readSimulatorStatus: vi.fn(),
}));

function instanceStatus(name: string, running: boolean) {
  return {
    name,
    staged: running,
    app: running ? 4301 : null,
    lastApp: running ? 4301 : null,
    crashed: false,
    runtime: running ? '0123456789ab' : null,
  };
}

function printed(): string {
  const out = capturedOutput();
  const reporter = new Reporter({ verbose: false, out, env: { NO_COLOR: '1' } });
  printSimulatorStatus(reporter, simulatorInstance('ts'));
  return out.text();
}

afterEach(() => {
  vi.clearAllMocks();
});

describe('printSimulatorStatus', () => {
  it('prints the runtimes, this instance first, then every other one', () => {
    vi.mocked(readSimulatorStatus).mockReturnValue({
      runtimes: [{ key: '0123456789ab', built: true }],
      instances: [instanceStatus('other', true), instanceStatus('ts', false)],
    });

    const text = printed();

    expect(text).toMatch(/Runtimes\s+0123456789ab\n/);
    expect(text.indexOf('ts  (this one)')).toBeLessThan(text.indexOf('other'));
    expect(text).toContain('running (pid 4301)');
    expect(text).toContain(`${simulatorInstance('ts').logPort}`);
  });

  it('says how to build a runtime when there is none', () => {
    vi.mocked(readSimulatorStatus).mockReturnValue({ runtimes: [], instances: [] });

    expect(printed()).toContain('none built: rn-tizen simulator build');
  });
});
