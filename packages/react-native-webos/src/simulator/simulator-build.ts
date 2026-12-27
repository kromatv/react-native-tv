import { join } from 'node:path';
import type { AppPackages } from '../app/app-packages.ts';
import { cacheDir } from '../cache-dir.ts';
import { buildsDir } from './paths.ts';
import { realpathSync } from 'node:fs';

/** What a build of the runtime for this computer is configured from. */
export interface SimulatorBuildInputs {
  readonly packages: AppPackages;
  readonly codegen: string;
  readonly hermesCompilers: string;
  readonly nativeLibrariesFile?: string;
}

// LLD by its flag: CMAKE_LINKER_TYPE needs CMake 3.29, and Ubuntu 24.04 has 3.28.
const LLD = {
  CMAKE_EXE_LINKER_FLAGS: '-fuse-ld=lld',
  CMAKE_SHARED_LINKER_FLAGS: '-fuse-ld=lld',
};

/** The CMake definitions that build the runtime for this computer instead of a TV. */
export function simulatorDefinitions({
  packages,
  codegen,
  hermesCompilers,
  nativeLibrariesFile = '',
}: SimulatorBuildInputs): Record<string, string> {
  return {
    RN_WEBOS_SIMULATOR: 'ON',
    CMAKE_BUILD_TYPE: 'RelWithDebInfo',
    CMAKE_C_COMPILER: 'clang',
    CMAKE_CXX_COMPILER: 'clang++',
    ...(process.platform === 'linux' ? LLD : {}),
    RN_WEBOS_CACHE_DIR: cacheDir(),
    REACT_NATIVE_DIR: realpathSync(packages.reactNative.dir),
    RN_WEBOS_CODEGEN_DIR: codegen,
    RN_WEBOS_HERMES_HOST_COMPILERS: hermesCompilers,
    EXPO_MODULES_CORE_DIR: realpathSync(packages.expoModulesCore.dir),
    EXPO_MODULES_JSI_DIR: realpathSync(packages.expoModulesJsi.dir),
    RN_WEBOS_LIBRARIES_FILE: nativeLibrariesFile,
    RN_WEBOS_SKIA_ROOT: join(buildsDir(), 'skia'),
  };
}

/** What lets ccache serve one build directory's objects to the next: paths hashed relative to it. */
export function ccacheEnvironment(buildDir: string): Record<string, string> {
  return { CCACHE_BASEDIR: buildDir, CCACHE_NOHASHDIR: '1' };
}
