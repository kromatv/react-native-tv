/** A value of a property list. */
export type PropertyListValue =
  | string
  | number
  | boolean
  | readonly PropertyListValue[]
  | { readonly [key: string]: PropertyListValue };

const HEADER = `<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
`;

const escaped = (text: string) =>
  text.replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('>', '&gt;');

const numberElement = (value: number) =>
  Number.isInteger(value) ? `<integer>${value}</integer>` : `<real>${value}</real>`;

function element(value: PropertyListValue): string {
  if (typeof value === 'string') return `<string>${escaped(value)}</string>`;
  if (typeof value === 'number') return numberElement(value);
  if (typeof value === 'boolean') return `<${value}/>`;
  if (Array.isArray(value)) return `<array>${value.map(element).join('')}</array>`;
  const entries = Object.entries(value).map(
    ([key, held]) => `<key>${escaped(key)}</key>${element(held)}`,
  );
  return `<dict>${entries.join('')}</dict>`;
}

/** Writes `value` as an XML property list, the format of `Info.plist`. */
export function propertyList(value: PropertyListValue): string {
  return `${HEADER}<plist version="1.0">${element(value)}</plist>\n`;
}
