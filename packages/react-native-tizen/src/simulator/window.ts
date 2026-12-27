import type { SimulatorInstance } from './instance.ts';
import { sendControl } from './simulator.ts';

/** Shows the screen of `instance` in a window; its keyboard and pointer are the remote's. */
export function showWindow(instance: SimulatorInstance): void {
  sendControl(instance, 'window', ['shown']);
}
