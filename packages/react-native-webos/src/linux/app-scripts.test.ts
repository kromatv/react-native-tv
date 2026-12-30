import { execFile } from 'node:child_process';
import { createHash } from 'node:crypto';
import {
  existsSync,
  mkdirSync,
  mkdtempSync,
  readdirSync,
  readFileSync,
  rmSync,
  writeFileSync,
} from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { promisify } from 'node:util';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { plainPng } from '../package/png.fixtures.ts';
import { stageLinuxApp } from './app-dir.ts';
import { fakeInputs, fakeLinuxApp } from './linux-app.fixtures.ts';
import { writeReleaseFiles } from './release-files.ts';
import { writeProgram, writeSteam } from './steam.fixtures.ts';

vi.mock('../package/app-config-file.ts', () => ({ writeAppConfig: vi.fn(async () => {}) }));
vi.mock('../package/strip-executable.ts', () => ({ stripExecutable: vi.fn() }));

const run = promisify(execFile);
const UPDATES = 'https://example.com/tv/latest.json';
const APP_ID = 1234567890;
const PRINT_ENVIRONMENT = '#!/bin/sh\nenv\necho "arguments: $*"\n';
const CURL = `
for argument; do case "$argument" in
  https:*) url="$argument" ;;
  -o) to_next=1; continue ;;
esac
[ -n "$to_next" ] && out="$argument"
to_next=; done
if [ -n "$out" ]; then exec cp "$SERVED/\${url##*/}" "$out"; else exec cat "$SERVED/\${url##*/}"; fi`;

let root: string;
let home: string;
let programs: string;
let served: string;
let appImage: string;
let installed: string;

const inHome = (...path: string[]) => join(home, ...path);
const log = (name = 'log.txt') => inHome('.local/state/org.example.demo', name);
const text = (file: string) => readFileSync(file, 'utf8');

async function start(file: string, args: string[] = [], env: Record<string, string> = {}) {
  const { stdout } = await run(file, args, {
    env: { HOME: home, PATH: `${programs}:/usr/bin:/bin`, SERVED: served, ...env },
  });
  return stdout;
}

function writeFakeAppImage(file: string, version: string): void {
  writeProgram(
    dirname(file),
    file.slice(dirname(file).length + 1),
    `# ${version}\nAPPIMAGE="$(readlink -f "$0")" exec "${join(root, 'AppDir', 'AppRun')}" "$@"`,
  );
}

async function publish(version: string): Promise<string[]> {
  const file = join(served, 'Demo-TV-1.2.3-x86_64.AppImage');
  writeFakeAppImage(file, version);
  const { config } = fakeLinuxApp(root);
  return writeReleaseFiles({ ...config, feed: UPDATES }, file, served);
}

beforeEach(async () => {
  root = mkdtempSync(join(tmpdir(), 'rn-linux-scripts-'));
  home = join(root, 'home');
  programs = join(root, 'programs');
  served = join(root, 'served');
  appImage = join(root, 'Downloads', 'Demo-TV-1.2.3-x86_64.AppImage');
  installed = inHome('Applications', 'Demo-TV.AppImage');
  for (const dir of [home, programs, served]) mkdirSync(dir);
  writeProgram(programs, 'curl', CURL);
  writeFileSync(join(root, 'hero.png'), plainPng(4, 4));
  const settings = { updates: UPDATES, steam: { hero: 'hero.png' } };
  await stageLinuxApp(fakeInputs(root, settings, PRINT_ENVIRONMENT), join(root, 'AppDir'));
  writeFakeAppImage(appImage, 'first');
});

afterEach(() => {
  rmSync(root, { recursive: true, force: true });
});

describe.skipIf(process.platform !== 'linux')('AppRun', () => {
  it('starts the app on its own resources and data directory', async () => {
    const output = await start(appImage, ['--demo']);

    expect(output).toContain(`RN_WEBOS_RESOURCE_DIR=${join(root, 'AppDir', 'usr/share/app')}\n`);
    expect(output).toContain(`RN_WEBOS_APP_DATA_DIR=${inHome('.local/share/org.example.demo')}\n`);
    expect(output).toContain('arguments: --demo\n');
  });

  it("puts back the system's libraries where Steam put its own first", async () => {
    const steam = { LD_LIBRARY_PATH: '/steam/lib', SYSTEM_LD_LIBRARY_PATH: '' };

    expect(await start(appImage, [], steam)).not.toMatch(/^LD_LIBRARY_PATH=/m);
    expect(await start(appImage, [], { LD_LIBRARY_PATH: '/opt/lib' })).toMatch(
      /^LD_LIBRARY_PATH=\/opt\/lib$/m,
    );
  });
});

describe.skipIf(process.platform !== 'linux')('the first start of a downloaded app', () => {
  const desktop = { DISPLAY: ':0' };
  const answer = (code: number) =>
    writeProgram(programs, 'kdialog', `echo "$*" >> "${home}/dialogs"\nexit ${code}`);

  it('installs it when its owner says so', async () => {
    answer(0);

    const output = await start(appImage, [], desktop);

    expect(output).toContain('Demo TV is installed.');
    expect(existsSync(installed)).toBe(true);
    expect(text(inHome('dialogs'))).toContain('Install Demo TV on this computer?');
  });

  it('opens it as it is when its owner says so', async () => {
    answer(1);

    expect(await start(appImage, [], desktop)).toContain('RN_WEBOS_RESOURCE_DIR=');
    expect(existsSync(installed)).toBe(false);
  });

  it('does neither when its owner closes the question', async () => {
    answer(2);

    expect(await start(appImage, [], desktop)).toBe('');
    expect(existsSync(installed)).toBe(false);
  });

  it('asks nothing in Game Mode, nor once it is installed', async () => {
    answer(2);
    const gameMode = { ...desktop, GAMESCOPE_WAYLAND_DISPLAY: 'gamescope-0' };

    expect(await start(appImage, [], gameMode)).toContain('RN_WEBOS_RESOURCE_DIR=');
    await start(appImage, ['--install']);
    await start(installed, [], desktop);
    expect(text(log())).toContain('RN_WEBOS_RESOURCE_DIR=');
    expect(existsSync(inHome('dialogs'))).toBe(false);
  });
});

describe.skipIf(process.platform !== 'linux')(
  'the first start of an app with its own installer',
  () => {
    const WINDOW = `#!/bin/sh
if [ "$1" != --setup ]; then env; exit; fi
[ "$ANSWER" != 0 ] || "$2" --quiet || true
exit "$ANSWER"`;
    const answered = (answer: string) => ({ DISPLAY: ':0', ANSWER: answer });

    beforeEach(async () => {
      const settings = { installer: { component: 'installer' } };
      await stageLinuxApp(fakeInputs(root, settings, WINDOW), join(root, 'AppDir'));
      writeProgram(programs, 'kdialog', `echo "$*" >> "${home}/dialogs"\nexit 2`);
    });

    it('opens what its window installed, with no other window', async () => {
      await start(appImage, [], answered('0'));

      expect(text(installed)).toBe(text(appImage));
      expect(text(log())).toContain('RN_WEBOS_RESOURCE_DIR=');
      expect(existsSync(inHome('dialogs'))).toBe(false);
    });

    it('opens it as it is, or closes, as its window says', async () => {
      expect(await start(appImage, [], answered('4'))).toContain('RN_WEBOS_RESOURCE_DIR=');
      expect(await start(appImage, [], answered('3'))).toBe('');
      expect(existsSync(installed)).toBe(false);
      expect(existsSync(inHome('dialogs'))).toBe(false);
    });

    it("asks in the desktop's own window when that one does not open", async () => {
      expect(await start(appImage, [], answered('1'))).toBe('');

      expect(text(inHome('dialogs'))).toContain('Install Demo TV on this computer?');
    });
  },
);

describe.skipIf(process.platform !== 'linux')('install without a word', () => {
  const quietly = () =>
    start(join(root, 'AppDir', 'usr', 'share', 'setup', 'install.sh'), ['--quiet'], {
      APPIMAGE: appImage,
      DISPLAY: ':0',
    });

  it('says nothing, and that Steam has the app by its exit code', async () => {
    writeProgram(programs, 'kdialog', `echo "$*" >> "${home}/dialogs"`);
    expect(await quietly()).toBe('');

    const shortcut = { appid: APP_ID, AppName: 'Demo TV', Exe: `"${installed}"` };
    writeSteam(home, programs, shortcut);

    await expect(quietly()).rejects.toMatchObject({ code: 10, stdout: '' });
    expect(existsSync(inHome('dialogs'))).toBe(false);
  });
});

describe.skipIf(process.platform !== 'linux')('the logs', () => {
  it('keep what the installed app wrote, this start and the one before', async () => {
    await start(appImage, ['--install']);

    await start(installed, ['--first']);
    expect(await start(installed, ['--second'])).toBe('');

    expect(text(log())).toContain('arguments: --second\n');
    expect(text(log('log.previous.txt'))).toContain('arguments: --first\n');
  });

  it('open in the file manager from the menu entry', async () => {
    writeProgram(programs, 'xdg-open', `echo "opened $*"`);
    await start(appImage, ['--install']);

    expect(await start(installed, ['--logs'])).toBe(`opened ${dirname(log())}\n`);
    expect(existsSync(dirname(log()))).toBe(true);
  });
});

describe.skipIf(process.platform !== 'linux')('install', () => {
  it('copies the app to Applications and gives it a menu entry', async () => {
    const output = await start(appImage, ['--install']);

    const entry = text(inHome('.local/share/applications/org.example.demo.desktop'));
    expect(output).toContain('Demo TV is installed. It is in the applications menu.');
    expect(text(installed)).toBe(text(appImage));
    expect(entry).toContain(`\nExec=${installed}\n`);
    expect(entry).not.toMatch(/@[A-Z]+@/);
    expect(existsSync(inHome('.local/share/icons/hicolor/512x512/apps/org.example.demo.png'))).toBe(
      true,
    );
  });

  it('puts the app in the Steam library with its pictures and the gamepad layout', async () => {
    const shortcut = { appid: APP_ID, AppName: 'Demo TV', Exe: `"${installed}"` };
    const account = writeSteam(home, programs, shortcut);

    const output = await start(appImage, ['--install']);

    const entry = encodeURIComponent(inHome('.local/share/applications/org.example.demo.desktop'));
    expect(output).toContain('it is in your library, under Non-Steam.');
    expect(text(inHome('asked'))).toBe(`steam://addnonsteamgame/${entry}\n`);
    expect(readdirSync(join(account.config, 'grid'))).toEqual([`${APP_ID}_hero.png`]);
    expect(text(account.layouts)).toBe(
      '"controller_config"\n{\n\t"demo tv"\n\t{\n\t\t"template"\t\t"controller_neptune_gamepad_joystick.vdf"\n\t}\n}\n',
    );
  });

  it('asks Steam once, and keeps the layout its owner chose', async () => {
    const shortcut = { appid: APP_ID, AppName: 'Demo TV', Exe: `"${installed}"` };
    const account = writeSteam(home, programs, shortcut);
    const chosen = '"controller_config"\n{\n\t"demo tv"\n\t{\n\t\t"workshop"\t\t"42"\n\t}\n}\n';
    mkdirSync(dirname(account.layouts), { recursive: true });
    writeFileSync(account.layouts, chosen);

    await start(appImage, ['--install']);
    await start(installed, ['--install']);

    expect(text(inHome('asked')).split('\n')).toHaveLength(2);
    expect(text(account.layouts)).toBe(chosen);
  });

  it('removes the app and keeps what it holds for its user', async () => {
    mkdirSync(inHome('.local/share/org.example.demo'), { recursive: true });
    await start(appImage, ['--install']);

    const output = await start(installed, ['--uninstall']);

    expect(output).toContain('Demo TV is removed.');
    expect(existsSync(installed)).toBe(false);
    expect(readdirSync(inHome('.local/share/applications'))).toEqual([]);
    expect(existsSync(inHome('.local/share/org.example.demo'))).toBe(true);
  });
});

describe.skipIf(process.platform !== 'linux')('the published installer', () => {
  it('downloads the app its feed names and installs it', async () => {
    const [, script = ''] = await publish('second');

    const output = await start('/bin/sh', [script]);

    expect(output).toContain('Demo TV is installed.');
    expect(text(installed)).toContain('# second\n');
  });

  it('refuses a download that is not the one its feed names', async () => {
    const [, script = ''] = await publish('second');
    writeFakeAppImage(join(served, 'Demo-TV-1.2.3-x86_64.AppImage'), 'other');

    await expect(start('/bin/sh', [script])).rejects.toThrow('The download is damaged.');

    expect(existsSync(installed)).toBe(false);
  });
});

describe.skipIf(process.platform !== 'linux')('update', () => {
  const update = join('AppDir', 'usr', 'share', 'setup', 'update.sh');
  const digest = () => createHash('sha256').update(readFileSync(installed)).digest('hex');

  it('replaces the installed app with the one its feed names', async () => {
    const [feed = ''] = await publish('second');
    await start(appImage, ['--install']);

    await start(join(root, update), [String(process.pid)], { APPIMAGE: installed });

    expect(text(installed)).toContain('# second\n');
    expect(text(feed)).toContain(digest());
  });

  it('leaves an app alone that was not installed', async () => {
    await publish('second');

    await start(join(root, update), [String(process.pid)], { APPIMAGE: appImage });

    expect(text(appImage)).toContain('# first\n');
    expect(existsSync(installed)).toBe(false);
  });

  it('keeps the installed app when the download is damaged', async () => {
    await publish('second');
    await start(appImage, ['--install']);
    writeFakeAppImage(join(served, 'Demo-TV-1.2.3-x86_64.AppImage'), 'other');

    const updated = start(join(root, update), [String(process.pid)], { APPIMAGE: installed });

    await expect(updated).rejects.toThrow();
    expect(text(installed)).toContain('# first\n');
  });
});
