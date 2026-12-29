import type { Paint } from '../paint.ts';
import type { Command, OptionSpec } from './command.ts';

/** One of this package's command-line programs. */
export interface Program {
  readonly name: string;
  readonly summary: string;
  readonly commands: readonly Command[];
}

function optionLabel(name: string, spec: OptionSpec): string {
  const short = spec.short === undefined ? '' : `, -${spec.short}`;
  const value = spec.type === 'string' ? ` ${spec.placeholder ?? '<value>'}` : '';
  return `--${name}${short}${value}`;
}

function table(rows: readonly (readonly [string, string])[], paint: Paint): string[] {
  const width = Math.max(...rows.map(([label]) => label.length)) + 3;
  return rows.map(([label, text]) => `  ${paint('bold', label.padEnd(width))}${text}`);
}

/** The help `program` prints with no command, or with `--help`. */
export function programHelp(program: Program, version: string, paint: Paint): string {
  return [
    `${paint('bold', program.name)} ${version}: ${program.summary}`,
    '',
    `Usage: ${program.name} <command> [options]`,
    '',
    'Commands',
    ...table(
      program.commands.map((command) => [command.name, command.summary]),
      paint,
    ),
    '',
    `Run ${program.name} <command> --help for a command's options.`,
  ].join('\n');
}

/** The help `<program> <command> --help` prints. */
export function commandHelp(program: Program, command: Command, paint: Paint): string {
  const options = Object.entries(command.options).map(
    ([name, spec]) => [optionLabel(name, spec), spec.description] as const,
  );
  const lines = [`Usage: ${program.name} ${command.name} [options]`, '', command.summary];
  if (options.length > 0) lines.push('', 'Options', ...table(options, paint));
  if (command.examples.length > 0) {
    lines.push('', 'Examples', ...command.examples.map((example) => `  ${example}`));
  }
  return lines.join('\n');
}
