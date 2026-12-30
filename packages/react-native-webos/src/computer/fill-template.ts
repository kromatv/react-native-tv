import { readFile, writeFile } from 'node:fs/promises';

const PLACEHOLDER = /@([A-Z_]+)@/g;

/** What the placeholders of a template stand for. */
export type TemplateValues = Readonly<Record<string, string>>;

/** Replaces each `@NAME@` of `template` that `values` names, and leaves the others. */
export function filled(template: string, values: TemplateValues): string {
  return template.replace(PLACEHOLDER, (placeholder, name: string) => values[name] ?? placeholder);
}

/** Writes the template at `source` to `target` with `values` in it. */
export async function fillTemplate(
  source: string,
  target: string,
  values: TemplateValues,
  mode = 0o644,
): Promise<void> {
  await writeFile(target, filled(await readFile(source, 'utf8'), values), { mode });
}
