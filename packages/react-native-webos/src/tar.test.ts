import { join } from 'node:path';
import { afterEach, describe, expect, it, vi } from 'vitest';
import { tarProgram } from './tar.ts';

afterEach(() => {
  vi.unstubAllGlobals();
});

describe('tarProgram', () => {
  it("is the one on PATH, but Windows' own on Windows", () => {
    vi.stubGlobal('process', { ...process, platform: 'linux' });
    const linux = tarProgram();
    vi.stubGlobal('process', { ...process, platform: 'win32' });
    const windows = tarProgram({ SystemRoot: 'D:' });

    expect(linux).toBe('tar');
    expect(windows).toBe(join('D:', 'System32', 'tar.exe'));
  });
});
