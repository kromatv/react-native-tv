import { describe, expect, it } from 'vitest';
import { selectFor } from '../../react-native-overrides/Libraries/Utilities/select-for.ts';

describe('selectFor', () => {
  it('prefers the webos entry over every other', () => {
    expect(selectFor('webos', { webos: 't', android: 'a', native: 'n', default: 'd' })).toBe('t');
  });

  it('takes the entry of the platform it is asked for, and no other TV', () => {
    expect(selectFor('linux', { webos: 'w', linux: 'l', android: 'a' })).toBe('l');
    expect(selectFor('linux', { webos: 'w', android: 'a' })).toBe('a');
  });

  it('falls back to android, since the bundle runs the Android sources', () => {
    expect(selectFor('webos', { ios: 'i', android: 'a', native: 'n', default: 'd' })).toBe('a');
  });

  it('falls back to native, then default', () => {
    expect(selectFor('webos', { ios: 'i', native: 'n', default: 'd' })).toBe('n');
    expect(selectFor('webos', { ios: 'i', default: 'd' })).toBe('d');
  });

  it('never picks the ios entry', () => {
    expect(selectFor('webos', { ios: 'i' })).toBeUndefined();
  });

  it('takes a present key even when its value is undefined, as React Native does', () => {
    expect(selectFor('webos', { android: undefined, default: 'd' })).toBeUndefined();
  });
});
