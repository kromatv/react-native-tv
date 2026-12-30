import { readPng } from '../package/app-icons.ts';
import { encodePng } from '../package/png-encode.ts';
import { decodePng, type RgbaImage } from '../package/png-image.ts';
import { fitImage } from '../package/scale-image.ts';

const PLAIN_SIZE = 512;
const PLAIN_COLOR = [38, 41, 48, 255] as const;

function plainIcon(): RgbaImage {
  const pixels = new Uint8Array(PLAIN_SIZE * PLAIN_SIZE * 4);
  for (let at = 0; at < pixels.byteLength; at += 4) pixels.set(PLAIN_COLOR, at);
  return { width: PLAIN_SIZE, height: PLAIN_SIZE, pixels };
}

/**
 * Reads the PNG `icon` of the app at `root`, or makes a plain one when it has
 * none. `hint` says what to do about one that cannot be read.
 */
export async function readAppIcon(
  root: string,
  icon: string | undefined,
  hint: string,
): Promise<RgbaImage> {
  return icon === undefined
    ? plainIcon()
    : readPng(root, icon, { what: 'app icon', hint }, decodePng);
}

/** An icon as a square PNG of `size`. */
export function iconPng(icon: RgbaImage, size: number): Uint8Array {
  return encodePng(fitImage(icon, size, size));
}
