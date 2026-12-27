import { readFileSync } from 'node:fs';
import { inflateSync } from 'node:zlib';

const SIGNATURE_LENGTH = 8;
const CHUNK_OVERHEAD = 12;
const TYPE_OFFSET = 4;
const DATA_OFFSET = 8;
// A picture of one color inflates to its channels, the row filters and zeros.
const BYTE_VALUES_OF_ONE_COLOR = 16;

function imageData(png: Buffer): Buffer {
  const parts: Buffer[] = [];
  let chunk = SIGNATURE_LENGTH;
  while (chunk < png.length) {
    const length = png.readUInt32BE(chunk);
    const data = chunk + DATA_OFFSET;
    if (png.toString('latin1', chunk + TYPE_OFFSET, data) === 'IDAT') {
      parts.push(png.subarray(data, data + length));
    }
    chunk += CHUNK_OVERHEAD + length;
  }
  return inflateSync(Buffer.concat(parts));
}

const file = process.argv[2];
if (file === undefined) throw new Error('usage: check-screenshot.ts <file.png>');
if (new Set(imageData(readFileSync(file))).size <= BYTE_VALUES_OF_ONE_COLOR) {
  console.log(`::error title=Empty screenshot::${file} has one color: the app drew nothing.`);
  process.exit(1);
}
