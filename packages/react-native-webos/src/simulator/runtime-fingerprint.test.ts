import { cpSync, mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it } from 'vitest';
import { runtimeFingerprint } from './runtime-fingerprint.ts';
import type { SimulatorSystem } from './system.ts';

let root: string;

function write(path: string, content: string): void {
  const file = join(root, path);
  mkdirSync(dirname(file), { recursive: true });
  writeFileSync(file, content);
}

function fingerprint(system?: SimulatorSystem): string {
  const packages = ['library', 'runtime'].map((name) => ({ name, dir: join(root, name) }));
  return runtimeFingerprint(packages, system);
}

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-webos-fingerprint-'));
  write('runtime/CMakeLists.txt', 'project(runtime)');
  write('runtime/host/main.cpp', 'int main() {}');
  write('library/package.json', '{"version":"1.0.0"}');
  write('library/src/GaugeNativeComponent.ts', 'export default 1;');
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
});

describe('runtimeFingerprint', () => {
  it('is the same for the same sources elsewhere, in any order', () => {
    const copy = join(root, 'elsewhere');
    cpSync(join(root, 'runtime'), join(copy, 'runtime'), { recursive: true });
    cpSync(join(root, 'library'), join(copy, 'library'), { recursive: true });
    const packages = ['runtime', 'library'].map((name) => ({ name, dir: join(copy, name) }));

    expect(runtimeFingerprint(packages)).toBe(fingerprint());
    expect(fingerprint()).toMatch(/^[0-9a-f]{12}$/);
  });

  it.each([
    ['a source', 'runtime/host/main.cpp'],
    ['a new header', 'library/webos/Gauge.h'],
    ['a codegen spec', 'library/src/GaugeNativeComponent.ts'],
    ["a library's version", 'library/package.json'],
  ])('changes with %s', (_what, path) => {
    const before = fingerprint();

    write(path, 'changed');

    expect(fingerprint()).not.toBe(before);
  });

  it.each([
    ['a native test', 'runtime/host/main.test.cpp'],
    ['JavaScript', 'library/src/index.ts'],
    ["another platform's code", 'library/android/gauge.cpp'],
    ['a dependency installed inside', 'library/node_modules/other/other.cpp'],
  ])('ignores %s', (_what, path) => {
    const before = fingerprint();

    write(path, 'changed');

    expect(fingerprint()).toBe(before);
  });

  it('tells systems and processors apart', () => {
    expect(fingerprint({ platform: 'linux', arch: 'x64' })).not.toBe(
      fingerprint({ platform: 'linux', arch: 'arm64' }),
    );
    expect(fingerprint({ platform: 'linux', arch: 'arm64' })).not.toBe(
      fingerprint({ platform: 'darwin', arch: 'arm64' }),
    );
  });
});
