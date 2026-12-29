import { existsSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

/** The module the webOS Babel transformer fills with a bundle's Intl polyfills and locale data. */
export const INTL_LOCALE_DATA_MODULE = 'react-native-overrides/intl/locale-data.ts';

/** The services FormatJS adds on top of Hermes' own Intl, and the package of each. */
export const INTL_POLYFILLS = {
  PluralRules: '@formatjs/intl-pluralrules',
  NumberFormat: '@formatjs/intl-numberformat',
  RelativeTimeFormat: '@formatjs/intl-relativetimeformat',
} as const;

/** The default when an app names no locales. */
export const DEFAULT_INTL_LOCALES = ['en'] as const;

/** The locales `RN_WEBOS_INTL_LOCALES` names, comma separated. */
export function parseIntlLocales(value: string | undefined): string[] {
  return (value ?? '')
    .split(',')
    .map((locale) => locale.trim())
    .filter((locale) => locale !== '');
}

function hasData(polyfill: string, locale: string): boolean {
  try {
    return existsSync(fileURLToPath(import.meta.resolve(`${polyfill}/locale-data/${locale}.js`)));
  } catch {
    return false;
  }
}

function fallbacks(locale: string): string[] {
  const subtags = locale.split('-');
  return subtags.map((_, dropped) => subtags.slice(0, subtags.length - dropped).join('-'));
}

// FormatJS files a language's default region under the language: no `pt-BR.js`,
// since `pt.js` is Brazilian and registers `pt-BR` itself.
function intlDataLocale(polyfill: string, locale: string): string | undefined {
  return fallbacks(locale).find((candidate) => hasData(polyfill, candidate));
}

function dataLocales(polyfill: string, locales: readonly string[]): string[] {
  return [...new Set(locales.map((locale) => intlDataLocale(polyfill, locale) ?? locale))];
}

function serviceSource([name, polyfill]: readonly [string, string], locales: string[]): string[] {
  return [
    `  addIntlService('${name}', () => {`,
    `    require('${polyfill}/polyfill-force.js');`,
    ...dataLocales(polyfill, locales).map(
      (locale) => `    require('${polyfill}/locale-data/${locale}.js');`,
    ),
    '  });',
  ];
}

/**
 * The source of {@link INTL_LOCALE_DATA_MODULE} for `locales`: each polyfill
 * and its data for every locale, loaded the first time the app reads the
 * service, with the device's locale as its default. A runtime built without
 * Intl skips it all. Empty for no locales.
 */
export function intlLocaleDataSource(locales: readonly string[]): string {
  if (locales.length === 0) return 'export {};\n';
  return [
    "if (typeof Intl === 'object') {",
    "  const { addIntlService, addNumberLocaleString } = require('./intl-service');",
    ...Object.entries(INTL_POLYFILLS).flatMap((service) => serviceSource(service, [...locales])),
    '  addNumberLocaleString(Number.prototype);',
    "  if (typeof BigInt === 'function') addNumberLocaleString(BigInt.prototype);",
    '}',
    'export {};',
    '',
  ].join('\n');
}

/** The locales of `locales` some polyfill has no data for, theirs or their language's. */
export function localesWithoutIntlData(locales: readonly string[]): string[] {
  return locales.filter((locale) =>
    Object.values(INTL_POLYFILLS).some(
      (polyfill) => intlDataLocale(polyfill, locale) === undefined,
    ),
  );
}
