import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import {
  addIntlService,
  addNumberLocaleString,
} from '../../react-native-overrides/intl/intl-service.ts';

const OWN = Object.getOwnPropertyDescriptors(Intl);

class Loaded {
  static __defaultLocale = 'ar';
  static supportedLocalesOf = (locales: readonly string[]): string[] => [...locales];
}

const putLoaded = () =>
  Object.defineProperty(Intl, 'PluralRules', { configurable: true, value: Loaded });

beforeEach(() => {
  Loaded.__defaultLocale = 'ar';
});

afterEach(() => {
  Object.defineProperties(Intl, OWN);
});

describe('addIntlService', () => {
  it('loads nothing until something reads the service', () => {
    const load = vi.fn(putLoaded);

    addIntlService('PluralRules', load);

    expect(load).not.toHaveBeenCalled();
  });

  it('gives the loaded service at the first read and loads it once', () => {
    const load = vi.fn(putLoaded);
    addIntlService('PluralRules', load);

    const reads = [Intl.PluralRules, Intl.PluralRules];

    expect(reads).toEqual([Loaded, Loaded]);
    expect(load).toHaveBeenCalledOnce();
  });

  it("defaults to the device's locale, not the first whose data loaded", () => {
    addIntlService('PluralRules', putLoaded);

    void Intl.PluralRules;

    expect(Loaded.__defaultLocale).toBe(new Intl.DateTimeFormat().resolvedOptions().locale);
  });

  it("puts the engine's own service back before it loads", () => {
    const own = Intl.PluralRules;
    let seen: unknown;
    addIntlService('PluralRules', () => {
      seen = Intl.PluralRules;
    });

    void Intl.PluralRules;

    expect(seen).toBe(own);
  });

  it('takes a service the app sets itself', () => {
    const load = vi.fn(putLoaded);
    addIntlService('PluralRules', load);

    Reflect.set(Intl, 'PluralRules', Loaded);

    expect(Intl.PluralRules).toBe(Loaded);
    expect(load).not.toHaveBeenCalled();
  });
});

describe('addNumberLocaleString', () => {
  it('loads NumberFormat and calls the method it put in place', () => {
    class Amount {
      toLocaleString(): string {
        return 'own';
      }
    }
    addNumberLocaleString(Amount.prototype);
    addIntlService('NumberFormat', () => {
      Object.defineProperty(Amount.prototype, 'toLocaleString', {
        value: (locale: string) => `loaded ${locale}`,
      });
    });

    expect(Reflect.apply(Amount.prototype.toLocaleString, new Amount(), ['fr'])).toBe('loaded fr');
  });
});
