import { preferDeviceLocale } from './prefer-device-locale';

/** A service FormatJS adds on top of Hermes' own Intl. */
export type IntlService = 'PluralRules' | 'NumberFormat' | 'RelativeTimeFormat';

function put(target: object, name: string, value: unknown): void {
  Object.defineProperty(target, name, {
    configurable: true,
    enumerable: false,
    writable: true,
    value,
  });
}

function restore(name: IntlService, own: PropertyDescriptor | undefined): void {
  if (own === undefined) Reflect.deleteProperty(Intl, name);
  else Object.defineProperty(Intl, name, own);
}

/**
 * Puts `name` on `Intl` without its code or its locale data: `load` brings
 * both, once, the first time something reads it.
 */
export function addIntlService(name: IntlService, load: () => void): void {
  const own = Object.getOwnPropertyDescriptor(Intl, name);
  Object.defineProperty(Intl, name, {
    configurable: true,
    enumerable: false,
    get: () => {
      restore(name, own);
      load();
      preferDeviceLocale(Intl[name]);
      return Intl[name];
    },
    set: (value: unknown) => put(Intl, name, value),
  });
}

/**
 * Has `toLocaleString` of numbers load `Intl.NumberFormat`, whose code
 * replaces it, the first time something calls it.
 */
export function addNumberLocaleString(prototype: object): void {
  put(prototype, 'toLocaleString', function toLocaleString(this: unknown, ...args: unknown[]) {
    Reflect.get(Intl, 'NumberFormat');
    return Reflect.apply(Reflect.get(prototype, 'toLocaleString'), this, args);
  });
}
