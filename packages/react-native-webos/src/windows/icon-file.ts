import { iconPng } from '../computer/app-icon.ts';
import type { RgbaImage } from '../package/png-image.ts';

// What the taskbar, the title bar and the desktop ask for from 100% to 250%, and 256 for the largest icons.
const SIZES = [16, 20, 24, 32, 40, 48, 64, 128, 256] as const;
const HEADER_BYTES = 6;
const ENTRY_BYTES = 16;
const ICON_TYPE = 1;
const COLOR_PLANES = 1;
const BITS_PER_PIXEL = 32;

/** An icon as a Windows `.ico` file, a PNG for each size Windows shows. */
export function icoFile(icon: RgbaImage): Buffer {
  const pictures = SIZES.map((size) => ({ size, png: iconPng(icon, size) }));
  const header = Buffer.alloc(HEADER_BYTES + ENTRY_BYTES * pictures.length);
  header.writeUInt16LE(ICON_TYPE, 2);
  header.writeUInt16LE(pictures.length, 4);
  let offset = header.length;
  for (const [index, { size, png }] of pictures.entries()) {
    const entry = HEADER_BYTES + ENTRY_BYTES * index;
    // A byte holds the size, and 0 stands for 256.
    header.writeUInt8(size % 256, entry);
    header.writeUInt8(size % 256, entry + 1);
    header.writeUInt16LE(COLOR_PLANES, entry + 4);
    header.writeUInt16LE(BITS_PER_PIXEL, entry + 6);
    header.writeUInt32LE(png.length, entry + 8);
    header.writeUInt32LE(offset, entry + 12);
    offset += png.length;
  }
  return Buffer.concat([header, ...pictures.map(({ png }) => png)]);
}
