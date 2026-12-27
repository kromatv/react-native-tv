import { afterEach, describe, expect, it, vi } from 'vitest';
import { runSync } from '../exec.ts';
import { atosFrameResolver } from './atos.ts';

vi.mock('../exec.ts', () => ({ runSync: vi.fn() }));

const LAUNCHER = '/runtime/host/react-native-webos';

afterEach(() => {
  vi.clearAllMocks();
});

describe('atosFrameResolver', () => {
  it("names the executable's own frames and leaves the others", () => {
    vi.mocked(runSync).mockReturnValue(
      'main (in react-native-webos) (main.cpp:42)\n0x0000000100000020\n',
    );
    const frames = [
      { library: 'libsystem_c.dylib', offset: '8' },
      { library: 'react-native-webos', offset: '1a' },
      { library: 'react-native-webos', offset: '20' },
    ];

    expect(atosFrameResolver(LAUNCHER)(frames)).toEqual([null, 'main (main.cpp:42)', null]);
    expect(runSync).toHaveBeenCalledWith(
      ['atos', '-o', LAUNCHER, '0x10000001a', '0x100000020'],
      expect.anything(),
    );
  });

  it('asks nothing for a crash outside the executable', () => {
    expect(atosFrameResolver(LAUNCHER)([{ library: 'dyld', offset: '8' }])).toEqual([null]);
    expect(runSync).not.toHaveBeenCalled();
  });

  it("names nothing without Xcode's command line tools", () => {
    vi.mocked(runSync).mockImplementation(() => {
      throw new Error('xcrun: error: invalid active developer path');
    });

    expect(atosFrameResolver(LAUNCHER)([{ library: 'react-native-webos', offset: '8' }])).toEqual([
      null,
    ]);
  });
});
