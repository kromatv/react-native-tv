import { FixableError } from '../errors.ts';
import type { Task } from '../task.ts';
import { guestIsHere } from './guest.ts';
import type { SimulatorInstance } from './instance.ts';
import { runInstanceScript } from './simulator.ts';

const VIEWER_TIMEOUT_MS = 15_000;
const VIEWER_POLL_MS = 250;

async function waitForViewer(url: string): Promise<void> {
  const deadline = Date.now() + VIEWER_TIMEOUT_MS;
  while (Date.now() < deadline) {
    const reachable = await fetch(url).then(
      (response) => response.ok,
      () => false,
    );
    if (reachable) return;
    await new Promise((resolve) => setTimeout(resolve, VIEWER_POLL_MS));
  }
  throw new FixableError(
    `The simulator's live screen did not come up at ${url}`,
    'Check the instance with `rn-webos simulator status`, then run `rn-webos simulator view` again.',
  );
}

/** Where the live screen of `instance` is on this computer. */
export function viewerUrl(instance: SimulatorInstance): string {
  return `http://127.0.0.1:${instance.viewerPort}/`;
}

/**
 * Serves the live screen and the remote of `instance` and returns their URL on
 * this computer, once it answers. Repeating it reuses a running viewer.
 */
export async function startViewer(task: Task, instance: SimulatorInstance): Promise<string> {
  await runInstanceScript(task, instance, 'view');
  const url = viewerUrl(instance);
  await waitForViewer(url);
  return url;
}

/** Opens `url` in this computer's default browser. */
export async function openInBrowser(task: Task, url: string): Promise<void> {
  await task.run([guestIsHere() ? 'xdg-open' : '/usr/bin/open', url]);
}
