import { UsageError } from '../cli/command.ts';

/** What a simulator runtime runs on, as Node names it. */
export interface SimulatorSystem {
  readonly platform: NodeJS.Platform;
  readonly arch: string;
}

const LABELS: Partial<Record<NodeJS.Platform, string>> = {
  darwin: 'macOS',
  linux: 'Linux',
  win32: 'Windows',
};

const CROSS_COMPILED: Readonly<Record<string, SimulatorSystem>> = {
  'windows-x64': { platform: 'win32', arch: 'x64' },
  'windows-arm64': { platform: 'win32', arch: 'arm64' },
};

/** The system this program runs on. */
export function thisSystem(): SimulatorSystem {
  return { platform: process.platform, arch: process.arch };
}

/** What people call the platform of `system`, such as macOS. */
export function platformLabel({ platform }: SimulatorSystem): string {
  return LABELS[platform] ?? platform;
}

/** The name of `system` in an archive's file name, such as `macos-arm64`. */
export function systemName(system: SimulatorSystem): string {
  return `${platformLabel(system).toLowerCase()}-${system.arch}`;
}

/** The system `--for` names, or this one when it was left out. */
export function chooseSystem(name: string | undefined): SimulatorSystem {
  if (name === undefined || name === systemName(thisSystem())) return thisSystem();
  const system = CROSS_COMPILED[name];
  if (system !== undefined) return system;
  throw new UsageError(
    `--for must be ${systemName(thisSystem())} or ${Object.keys(CROSS_COMPILED).join(' or ')}, got ${name}`,
    'simulator',
  );
}
