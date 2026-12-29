import { describe, expect, it } from 'vitest';
import {
  intlLocaleDataSource,
  localesWithoutIntlData,
  parseIntlLocales,
} from './intl-locale-data.ts';

describe('parseIntlLocales', () => {
  it('reads a comma-separated list and skips blanks', () => {
    expect(parseIntlLocales(' en, fr ,,')).toEqual(['en', 'fr']);
  });

  it('reads nothing from an unset variable', () => {
    expect(parseIntlLocales(undefined)).toEqual([]);
  });
});

describe('intlLocaleDataSource', () => {
  it('loads a service with its locale data only when the app reads it', () => {
    const source = intlLocaleDataSource(['en', 'fr']);

    expect(source).toContain(
      [
        "  addIntlService('PluralRules', () => {",
        "    require('@formatjs/intl-pluralrules/polyfill-force.js');",
        "    require('@formatjs/intl-pluralrules/locale-data/en.js');",
        "    require('@formatjs/intl-pluralrules/locale-data/fr.js');",
        '  });',
      ].join('\n'),
    );
  });

  it.each(['PluralRules', 'NumberFormat', 'RelativeTimeFormat'])('adds %s', (service) => {
    expect(intlLocaleDataSource(['en'])).toContain(`addIntlService('${service}'`);
  });

  it('skips everything on a runtime without Intl', () => {
    expect(intlLocaleDataSource(['en'])).toMatch(/^if \(typeof Intl === 'object'\) \{/);
  });

  it('loads the data of the language a regional locale falls back to', () => {
    const source = intlLocaleDataSource(['pt-BR', 'zh-Hans']);

    expect(source).toContain("require('@formatjs/intl-pluralrules/locale-data/pt.js');");
    expect(source).toContain("require('@formatjs/intl-pluralrules/locale-data/zh.js');");
    expect(source).toContain("require('@formatjs/intl-numberformat/locale-data/zh-Hans.js');");
  });

  it('loads one locale data file once when two locales share it', () => {
    const source = intlLocaleDataSource(['pt', 'pt-BR']);

    expect(source.split('intl-pluralrules/locale-data/pt.js')).toHaveLength(2);
  });

  it('stays an empty module without locales', () => {
    expect(intlLocaleDataSource([])).toBe('export {};\n');
  });
});

describe('localesWithoutIntlData', () => {
  it('names a locale no polyfill has data for', () => {
    expect(localesWithoutIntlData(['fr', 'xx-Nope'])).toEqual(['xx-Nope']);
  });

  it('accepts a regional locale whose language has data', () => {
    expect(localesWithoutIntlData(['pt-BR', 'zh-Hans', 'fr-CH'])).toEqual([]);
  });

  it('names a locale that is not a path inside the polyfill', () => {
    expect(localesWithoutIntlData(['../../fr'])).toEqual(['../../fr']);
  });
});
