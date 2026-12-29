import { describe, expect, it } from 'vitest';
import { painter } from '../paint.ts';
import type { Command } from './command.ts';
import { commandHelp, programHelp } from './help.ts';

const command: Command = {
  name: 'logs',
  summary: 'Stream the logs of a development build',
  options: {
    port: { type: 'string', placeholder: '<port>', description: 'Where to listen' },
    verbose: { type: 'boolean', short: 'v', description: 'Say more' },
  },
  examples: ['rn-webos logs --port 9000'],
  run: () => Promise.resolve(),
};

const program = { name: 'rn-webos', summary: 'build an app', commands: [command] };

describe('commandHelp', () => {
  it('lists every option with its value, short form and description, aligned', () => {
    expect(commandHelp(program, command, painter(false))).toBe(
      [
        'Usage: rn-webos logs [options]',
        '',
        'Stream the logs of a development build',
        '',
        'Options',
        '  --port <port>   Where to listen',
        '  --verbose, -v   Say more',
        '',
        'Examples',
        '  rn-webos logs --port 9000',
      ].join('\n'),
    );
  });
});

describe('programHelp', () => {
  it('lists every command with its summary', () => {
    expect(programHelp(program, '1.2.3', painter(false))).toContain(
      '  logs   Stream the logs of a development build',
    );
    expect(programHelp(program, '1.2.3', painter(false))).toContain('rn-webos 1.2.3: build an app');
  });
});
