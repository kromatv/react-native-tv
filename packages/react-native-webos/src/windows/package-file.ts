import { readFileSync } from 'node:fs';
import { mkdir, readdir, writeFile } from 'node:fs/promises';
import { join } from 'node:path';
import { filled } from '../computer/fill-template.ts';
import { RUNTIME_DIR } from '../package-paths.ts';
import { ensureLlvmMingw } from '../simulator/llvm-mingw.ts';
import type { Task } from '../task.ts';
import { executableName } from './app-dir.ts';
import { versionNumbers } from './executable-resources.ts';
import type { InstallerInputs } from './installer.ts';

const TEMPLATE = join(RUNTIME_DIR, 'windows', 'app', 'package.wxs');
const WINDOW_SOURCE = join(RUNTIME_DIR, 'windows', 'msi', 'app_window.cpp');
const VERSION_PARTS = 3;

const ENTITIES: Readonly<Record<string, string>> = {
  '&': '&amp;',
  '<': '&lt;',
  '>': '&gt;',
  '"': '&quot;',
};

const quoted = (text: string) =>
  `"${text.replaceAll(/[&<>"]/g, (letter) => ENTITIES[letter] ?? letter)}"`;

/** The elements of a package that put the app's files on the computer. */
interface PackagedFiles {
  /** The files and directories, nested as they are. */
  readonly tree: readonly string[];
  /** The ids of their components, one a file. */
  readonly components: readonly string[];
}

const SHORTCUTS = ['ProgramMenuFolder', 'DesktopFolder'];

// `wixl` points a shortcut inside a `File` at the feature, which shows no icon and repairs the app when it
// opens it: it names the program itself.
function shortcut(directory: string, file: string, title: string): string {
  return `<Shortcut Id="${directory}App" Directory="${directory}" Name=${quoted(title)} Target="[#${file}]" WorkingDirectory="INSTALLDIR"/>`;
}

/** Reads what is in `dir`; `program` is the file the computer's shortcuts open, called `title`. */
async function packagedFiles(
  dir: string,
  { program, title }: { readonly program: string; readonly title: string },
): Promise<PackagedFiles> {
  const components: string[] = [];
  let directories = 0;

  const fileElement = (path: string, name: string) => {
    const id = `File${components.length}`;
    components.push(id);
    const isProgram = path === join(dir, program);
    const shortcuts = isProgram
      ? SHORTCUTS.map((where) => shortcut(where, id, title)).join('')
      : '';
    return `<Component Id="${id}" Guid="*" Win64="yes"><File Id="${id}" Name=${quoted(name)} Source=${quoted(path)} KeyPath="yes"/>${shortcuts}</Component>`;
  };

  const treeOf = async (parent: string): Promise<string[]> => {
    const lines: string[] = [];
    const entries = await readdir(parent, { withFileTypes: true });
    for (const entry of entries.sort((first, second) => first.name.localeCompare(second.name))) {
      const path = join(parent, entry.name);
      if (entry.isDirectory()) {
        directories += 1;
        const opening = `<Directory Id="Directory${directories}" Name=${quoted(entry.name)}>`;
        lines.push(opening, ...(await treeOf(path)), '</Directory>');
      } else {
        lines.push(fileElement(path, entry.name));
      }
    }
    return lines;
  };

  const tree = await treeOf(dir);
  return { tree, components };
}

/** Compiles the library that shows the app's window, and returns the elements that call it. */
async function appWindow(task: Task, program: string, dir: string): Promise<string> {
  const library = join(dir, 'app-window.dll');
  const compiler = join(await ensureLlvmMingw(task), 'bin', 'x86_64-w64-mingw32-clang++');
  const flags = ['-std=c++23', '-Os', '-DUNICODE', '-shared', '-static', '-s'];
  await task.run([compiler, ...flags, '-o', library, WINDOW_SOURCE, '-lmsi', '-lshell32']);
  return `    <Property Id="APPPROGRAM" Value=${quoted(program)}/>
    <Binary Id="AppWindow" SourceFile=${quoted(library)}/>
    <CustomAction Id="ShowAppWindow" BinaryKey="AppWindow" DllEntry="ShowAppWindow" Return="check"/>
    <InstallUISequence>
      <Custom Action="ShowAppWindow" After="CostFinalize">NOT Installed AND UILevel = 5</Custom>
    </InstallUISequence>`;
}

/**
 * Packs the app's directory into a Windows Installer package at `target`: it
 * installs the app for every user of a computer, with no window under `/qn`.
 */
export async function writePackageFile(
  task: Task,
  { app, appDir, resources }: InstallerInputs,
  target: string,
): Promise<void> {
  const { title, version, installer, msi } = app.config;
  const program = executableName(app);
  const dir = join(app.windowsDir, 'build', 'msi');
  await mkdir(dir, { recursive: true });
  const { tree, components } = await packagedFiles(appDir, { program, title });
  const source = join(dir, 'package.wxs');
  const numbers = versionNumbers(version).split(',').slice(0, VERSION_PARTS);
  await writeFile(
    source,
    filled(readFileSync(TEMPLATE, 'utf8'), {
      TITLE: title,
      VERSION: numbers.join('.'),
      UPGRADE_CODE: msi?.upgradeCode ?? '',
      ICON: resources.icon,
      FILES: tree.join('\n'),
      COMPONENTS: components.map((id) => `<ComponentRef Id="${id}"/>`).join('\n'),
      APP_WINDOW: installer === undefined ? '' : await appWindow(task, `${title}\\${program}`, dir),
    }),
  );
  await task.run(['wixl', '--arch', 'x64', '--output', target, source]);
}
