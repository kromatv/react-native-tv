import { mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it } from 'vitest';
import type { MetroConfigLike } from '../metro/runtime-platform.ts';
import { PACKAGE_ROOT } from '../package-paths.ts';
import { withTvPlatform, withWindows } from './metro.ts';

const app: MetroConfigLike = { projectRoot: join(PACKAGE_ROOT, 'example') };
let root: string;

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-windows-metro-'));
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
});

function resolved(filePath: string): unknown {
  const resolveRequest = withWindows(app).resolver?.resolveRequest;
  const context = { resolveRequest: () => ({ type: 'sourceFile' as const, filePath }) };
  return resolveRequest?.(context, './screen', 'windows');
}

function written(directory: string): string {
  const dir = join(root, directory);
  mkdirSync(dir, { recursive: true });
  writeFileSync(join(dir, 'screen.ts'), '');
  writeFileSync(join(dir, 'screen.windows.ts'), '');
  return dir;
}

describe('withWindows', () => {
  it('adds windows to the platforms Metro knows, under the name an umbrella looks for', () => {
    expect(withTvPlatform(app).resolver?.platforms).toEqual(['ios', 'android', 'windows']);
  });

  it("takes the app's own file for Windows", () => {
    const dir = written('src');

    expect(resolved(join(dir, 'screen.ts'))).toMatchObject({
      filePath: join(dir, 'screen.windows.ts'),
    });
  });

  it("leaves a library's, which is for react-native-windows", () => {
    const dir = written(join('node_modules', 'library'));

    expect(resolved(join(dir, 'screen.ts'))).toMatchObject({ filePath: join(dir, 'screen.ts') });
  });
});
