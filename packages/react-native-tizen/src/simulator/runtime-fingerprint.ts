import { createHash, type Hash } from 'node:crypto';
import { readdirSync, readFileSync } from 'node:fs';
import { join, relative } from 'node:path';
import { thisSystem, type SimulatorSystem } from './system.ts';

/** A package whose native code a simulator runtime compiles in, and its name in the fingerprint. */
export interface FingerprintedPackage {
  readonly name: string;
  readonly dir: string;
}

const NATIVE_SOURCE = /(?:^CMakeLists\.txt|\.(?:c|cc|cpp|h|hpp|inc|in|cmake|json|patch|wrap|ini))$/;
const CODEGEN_SPEC = /(?:^Native[A-Z]\w*|NativeComponent)\.(?:js|ts|tsx)$/;
const NATIVE_TEST = /\.test\.(?:cpp|h)$/;
const OTHER_PLATFORMS = new Set(['node_modules', 'android', 'ios']);

function isCompiled(name: string): boolean {
  if (NATIVE_TEST.test(name)) return false;
  return NATIVE_SOURCE.test(name) || CODEGEN_SPEC.test(name);
}

function compiledFiles(dir: string): string[] {
  return readdirSync(dir, { withFileTypes: true }).flatMap((entry) => {
    const path = join(dir, entry.name);
    if (entry.isDirectory()) return OTHER_PLATFORMS.has(entry.name) ? [] : compiledFiles(path);
    return isCompiled(entry.name) ? [path] : [];
  });
}

function hashPackage(hash: Hash, pkg: FingerprintedPackage): void {
  const files = compiledFiles(pkg.dir).map((path) => ({
    path,
    name: relative(pkg.dir, path).replaceAll('\\', '/'),
  }));
  files.sort((left, right) => Buffer.compare(Buffer.from(left.name), Buffer.from(right.name)));
  for (const { path, name } of files) {
    const content = readFileSync(path);
    hash.update(`${pkg.name}\0${name}\0${content.length}\0`).update(content);
  }
}

/**
 * What a simulator runtime is made of, as twelve hexadecimal digits: the
 * sources each package compiles in, whatever directory holds them, and the
 * `system` it runs on. Two computers with the same app get the same fingerprint,
 * so one can run what the other built.
 */
export function runtimeFingerprint(
  packages: readonly FingerprintedPackage[],
  { platform, arch }: SimulatorSystem = thisSystem(),
): string {
  const hash = createHash('sha256').update(`${platform}-${arch}\0`);
  const sorted = [...packages].sort((left, right) => (left.name < right.name ? -1 : 1));
  for (const pkg of sorted) hashPackage(hash, pkg);
  return hash.digest('hex').slice(0, 12);
}
