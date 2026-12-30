import { beforeEach, describe, expect, it, vi } from 'vitest';

interface FakeInstaller {
  getConstants(): { isInstaller: boolean; canOpenOnce: boolean };
  install(): Promise<string>;
  finish(end: string): void;
}

const state = vi.hoisted(() => {
  const shared: { native: FakeInstaller | null } = { native: null };
  return shared;
});

vi.mock('react-native', () => ({ TurboModuleRegistry: { get: () => state.native } }));

async function loadInstaller() {
  vi.resetModules();
  return (await import('./installer.ts')).AppInstaller;
}

beforeEach(() => {
  state.native = {
    getConstants: vi.fn(() => ({ isInstaller: true, canOpenOnce: true })),
    install: vi.fn(async () => 'addedToSteam'),
    finish: vi.fn(),
  };
});

describe('AppInstaller', () => {
  it('installs, says how it went and closes its window through the native module', async () => {
    const installer = await loadInstaller();

    await expect(installer.install()).resolves.toBe('addedToSteam');
    installer.finish('open');

    expect(installer.isInstaller).toBe(true);
    expect(installer.canOpenOnce).toBe(true);
    expect(state.native?.finish).toHaveBeenCalledWith('open');
  });

  it('is no installer where the module is missing, such as on a TV', async () => {
    state.native = null;
    const installer = await loadInstaller();

    await expect(installer.install()).resolves.toBe('failed');
    installer.finish('close');

    expect(installer.isInstaller).toBe(false);
    expect(installer.canOpenOnce).toBe(false);
  });
});
