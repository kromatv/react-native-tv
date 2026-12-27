import { afterEach, describe, expect, it, vi } from 'vitest';
import { runSync } from '../exec.ts';
import { atosFrameResolver } from './atos.ts';

vi.mock('../exec.ts', () => ({ runSync: vi.fn() }));

const LIBRARY = '/runtime/app/libreact-native-tizen.dylib';

afterEach(() => {
  vi.clearAllMocks();
});

describe('atosFrameResolver', () => {
  it("names the library's own frames and leaves the others", () => {
    vi.mocked(runSync).mockReturnValue(
      'start (in libreact-native-tizen.dylib) (ReactHost.cpp:42)\n0x0000000000000020\n',
    );
    const frames = [
      { library: 'libsystem_c.dylib', offset: '8' },
      { library: 'libreact-native-tizen.dylib', offset: '1a' },
      { library: 'libreact-native-tizen.dylib', offset: '20' },
    ];

    expect(atosFrameResolver(LIBRARY)(frames)).toEqual([null, 'start (ReactHost.cpp:42)', null]);
    expect(runSync).toHaveBeenCalledWith(
      ['atos', '-o', LIBRARY, '0x1a', '0x20'],
      expect.anything(),
    );
  });

  it('asks nothing for a crash outside the library', () => {
    expect(atosFrameResolver(LIBRARY)([{ library: 'dyld', offset: '8' }])).toEqual([null]);
    expect(runSync).not.toHaveBeenCalled();
  });

  it("names nothing without Xcode's command line tools", () => {
    vi.mocked(runSync).mockImplementation(() => {
      throw new Error('xcrun: error: invalid active developer path');
    });

    expect(
      atosFrameResolver(LIBRARY)([{ library: 'libreact-native-tizen.dylib', offset: '8' }]),
    ).toEqual([null]);
  });
});
