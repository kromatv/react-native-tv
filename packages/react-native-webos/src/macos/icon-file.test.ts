import { mkdtempSync, readdirSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, it } from 'vitest';
import { recordingTask } from '../fakes.fixtures.ts';
import { writeIconFile } from './icon-file.ts';
import { fakeMacosApp } from './macos-app.fixtures.ts';

let root: string;

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), 'rn-macos-icon-'));
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
});

describe('writeIconFile', () => {
  it('draws the icon at every size a Mac shows it, sharp screens included', async () => {
    const task = recordingTask();
    const app = fakeMacosApp(root);

    await writeIconFile(task, app, '/bundle/app.icns');

    const pictures = join(app.macosDir, 'build', 'app.iconset');
    expect(readdirSync(pictures)).toHaveLength(10);
    expect(readdirSync(pictures)).toContain('icon_512x512@2x.png');
    expect(task.commands).toEqual([
      ['iconutil', '--convert', 'icns', '--output', '/bundle/app.icns', pictures],
    ]);
  });
});
