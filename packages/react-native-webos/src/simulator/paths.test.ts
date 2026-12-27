import { win32 } from 'node:path';
import { describe, expect, it } from 'vitest';
import { runtimePath } from './paths.ts';

describe('runtimePath', () => {
  it('is the path itself where paths are the ones of a TV', () => {
    expect(runtimePath('/home/me/rn/data')).toBe('/home/me/rn/data');
  });

  it("starts at the drive's root on Windows", () => {
    expect(runtimePath(String.raw`C:\Users\me\rn\data`, win32)).toBe('/Users/me/rn/data');
  });
});
