import { afterEach, describe, expect, it, vi } from 'vitest';
import { chooseSystem, platformLabel, systemName, thisSystem } from './system.ts';

afterEach(() => {
  vi.unstubAllGlobals();
});

describe('chooseSystem', () => {
  it('is the system this runs on when none is named, or it is', () => {
    vi.stubGlobal('process', { ...process, platform: 'darwin', arch: 'arm64' });

    expect(chooseSystem(undefined)).toEqual(thisSystem());
    expect(chooseSystem('macos-arm64')).toEqual({ platform: 'darwin', arch: 'arm64' });
  });

  it('takes a Windows computer from anywhere', () => {
    expect(chooseSystem('windows-x64')).toEqual({ platform: 'win32', arch: 'x64' });
  });

  it('names the systems it takes', () => {
    expect(() => chooseSystem('beos')).toThrow('windows-x64 or windows-arm64, got beos');
  });
});

describe('systemName', () => {
  it('names a system Node has and people have no other name for', () => {
    const system = { platform: 'freebsd', arch: 'x64' } as const;

    expect(platformLabel(system)).toBe('freebsd');
    expect(systemName(system)).toBe('freebsd-x64');
  });
});
