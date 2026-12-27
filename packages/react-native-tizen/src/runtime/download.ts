import { createHash } from 'node:crypto';
import { createReadStream, createWriteStream, existsSync } from 'node:fs';
import { mkdir, rename, rm } from 'node:fs/promises';
import { dirname } from 'node:path';
import { Readable, Transform } from 'node:stream';
import { pipeline } from 'node:stream/promises';
import { FixableError } from '../errors.ts';

const NETWORK_HINT = 'Check the network connection, then try again.';
const NOT_FOUND = 404;

async function sha256Of(path: string): Promise<string> {
  const hash = createHash('sha256');
  await pipeline(createReadStream(path), hash);
  return hash.digest('hex');
}

function hashing(hash: ReturnType<typeof createHash>): Transform {
  return new Transform({
    transform(chunk: Buffer, _encoding, done) {
      hash.update(chunk);
      done(null, chunk);
    },
  });
}

function request(url: string): Promise<Response> {
  return fetch(url).catch((error: unknown) => {
    const reason = error instanceof Error ? error.message : String(error);
    throw new FixableError(`Downloading ${url} failed: ${reason}`, NETWORK_HINT);
  });
}

function httpError(url: string, status: number): FixableError {
  return new FixableError(`Downloading ${url} failed: HTTP ${status}`, NETWORK_HINT);
}

/** Whether `url` serves a file. */
export async function isPublished(url: string): Promise<boolean> {
  const response = await request(url);
  await response.body?.cancel();
  if (!response.ok && response.status !== NOT_FOUND) throw httpError(url, response.status);
  return response.ok;
}

/** Downloads `url` to `destination`, and returns false when nothing is published there. */
export async function downloadIfPublished(url: string, destination: string): Promise<boolean> {
  const response = await request(url);
  if (response.status === NOT_FOUND) return false;
  if (!response.ok || response.body === null) throw httpError(url, response.status);
  await mkdir(dirname(destination), { recursive: true });
  const partial = `${destination}.part-${process.pid}`;
  try {
    await pipeline(Readable.fromWeb(response.body), createWriteStream(partial));
    await rename(partial, destination);
  } finally {
    await rm(partial, { force: true });
  }
  return true;
}

/**
 * Downloads `url` to `destination` unless a file with the expected digest is
 * already there. The archive only lands once its digest matched.
 */
export async function downloadVerified(
  url: string,
  sha256: string,
  destination: string,
): Promise<void> {
  if (existsSync(destination) && (await sha256Of(destination)) === sha256) return;
  const response = await request(url);
  if (!response.ok || response.body === null) throw httpError(url, response.status);
  await mkdir(dirname(destination), { recursive: true });
  const partial = `${destination}.part-${process.pid}`;
  const hash = createHash('sha256');
  try {
    const body = Readable.fromWeb(response.body);
    await pipeline(body, hashing(hash), createWriteStream(partial));
    const actual = hash.digest('hex');
    if (actual !== sha256) {
      throw new FixableError(
        `${url} does not match its pinned digest (got ${actual})`,
        'The download was corrupted or the archive changed upstream. Try again; report it if it persists.',
      );
    }
    await rename(partial, destination);
  } finally {
    await rm(partial, { force: true });
  }
}
