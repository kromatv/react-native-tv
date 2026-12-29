/** An app's title as a file name. */
export function fileTitle({ title }: { readonly title: string }): string {
  return title.replaceAll(' ', '-');
}
