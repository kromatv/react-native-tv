import { mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it } from 'vitest';
import type { MetroConfigLike } from '../metro/runtime-platform.ts';
import { PACKAGE_ROOT } from '../package-paths.ts';
import { withMacos, withTvPlatform } from './metro.ts';

const app: MetroConfigLike = { projectRoot: join(PACKAGE_ROOT, 'example') };
let root: string;

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-macos-metro-'));
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
});

function resolved(filePath: string): unknown {
  const resolveRequest = withMacos(app).resolver?.resolveRequest;
  const context = { resolveRequest: () => ({ type: 'sourceFile' as const, filePath }) };
  return resolveRequest?.(context, './screen', 'macos');
}

function written(directory: string): string {
  const dir = join(root, directory);
  mkdirSync(dir, { recursive: true });
  writeFileSync(join(dir, 'screen.ts'), '');
  writeFileSync(join(dir, 'screen.macos.ts'), '');
  return dir;
}

describe('withMacos', () => {
  it('adds macos to the platforms Metro knows, under the name an umbrella looks for', () => {
    expect(withTvPlatform(app).resolver?.platforms).toEqual(['ios', 'android', 'macos']);
  });

  it("takes the app's own file for the Mac, and leaves a library's to react-native-macos", () => {
    const own = written('src');
    const library = written(join('node_modules', 'library'));

    expect(resolved(join(own, 'screen.ts'))).toMatchObject({
      filePath: join(own, 'screen.macos.ts'),
    });
    expect(resolved(join(library, 'screen.ts'))).toMatchObject({
      filePath: join(library, 'screen.ts'),
    });
  });
});
