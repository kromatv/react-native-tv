import { mkdtempSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { fakeApp } from '../app/app.fixtures.ts';
import { simulatorDefinitions } from './simulator-build.ts';

let root: string;

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-webos-build-'));
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
  vi.unstubAllGlobals();
});

describe('simulatorDefinitions', () => {
  it("builds for this computer, with LLD where the system's linker is not Apple's", () => {
    const inputs = {
      packages: fakeApp(root).packages,
      codegen: '/codegen',
      hermesCompilers: '/hermes/ImportHostCompilers.cmake',
    };

    vi.stubGlobal('process', { ...process, platform: 'linux' });
    const linux = simulatorDefinitions(inputs);
    vi.stubGlobal('process', { ...process, platform: 'darwin' });
    const mac = simulatorDefinitions(inputs);

    expect(linux).toMatchObject({
      RN_WEBOS_SIMULATOR: 'ON',
      RN_WEBOS_CODEGEN_DIR: '/codegen',
      RN_WEBOS_LIBRARIES_FILE: '',
      CMAKE_EXE_LINKER_FLAGS: '-fuse-ld=lld',
    });
    expect(mac).not.toHaveProperty('CMAKE_EXE_LINKER_FLAGS');
  });

  it('builds for Windows with llvm-mingw', () => {
    const windows = simulatorDefinitions({
      packages: fakeApp(root).packages,
      codegen: '/codegen',
      hermesCompilers: '/hermes/ImportHostCompilers.cmake',
      windows: { llvmMingw: '/llvm-mingw', arch: 'arm64' },
    });

    expect(windows).toMatchObject({
      CMAKE_TOOLCHAIN_FILE: expect.stringMatching(/windows\.cmake$/),
      CMAKE_SYSTEM_PROCESSOR: 'aarch64',
      LLVM_MINGW_DIR: '/llvm-mingw',
    });
    expect(windows).not.toHaveProperty('CMAKE_CXX_COMPILER');
  });
});
