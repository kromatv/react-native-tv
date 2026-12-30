import { createHash } from 'node:crypto';
import { createReadStream, statSync } from 'node:fs';
import { writeFile } from 'node:fs/promises';
import { basename, join } from 'node:path';
import { pipeline } from 'node:stream/promises';
import { fileTitle } from '../computer/file-title.ts';
import { installedFile, writeFilled } from './app-files.ts';
import type { LinuxAppConfig } from './linux-project.ts';

async function sha256Of(file: string): Promise<string> {
  const hash = createHash('sha256');
  await pipeline(createReadStream(file), hash);
  return hash.digest('hex');
}

/**
 * Writes to `dir`, beside the app's file, what the address of its feed serves:
 * the feed the installed app reads, and a script that downloads and installs
 * the app from a terminal. Returns their paths.
 */
export async function writeReleaseFiles(
  config: LinuxAppConfig & { readonly feed: string },
  appImage: string,
  dir: string,
): Promise<string[]> {
  const feed = join(dir, basename(new URL(config.feed).pathname));
  const script = join(dir, `install-${fileTitle(config)}.sh`);
  const release = {
    version: config.version,
    url: new URL(basename(appImage), config.feed).href,
    sha256: await sha256Of(appImage),
    size: statSync(appImage).size,
  };
  const values = {
    NAME: config.title,
    FILE: installedFile(config),
    UPDATES: config.feed,
  };
  await writeFile(feed, `${JSON.stringify(release, null, 2)}\n`);
  await writeFilled('get.sh', script, values, 0o755);
  return [feed, script];
}
