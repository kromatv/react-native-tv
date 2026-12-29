interface LocaleService {
  supportedLocalesOf(locales: readonly string[]): string[];
}

/**
 * Makes the device's locale, as Hermes' own Intl resolves it, the default of
 * a service FormatJS adds, which otherwise defaults to the first locale whose
 * data loaded.
 */
export function preferDeviceLocale(service: LocaleService): void {
  const device = new Intl.DateTimeFormat().resolvedOptions().locale;
  const [supported] = service.supportedLocalesOf([device]);
  if (supported !== undefined && '__defaultLocale' in service) {
    Reflect.set(service, '__defaultLocale', supported);
  }
}
