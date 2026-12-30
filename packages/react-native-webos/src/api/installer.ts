import { TurboModuleRegistry, type TurboModule } from 'react-native';

/**
 * How an installation went: `addedToSteam` and `missingInSteam` say whether a computer with
 * Steam has the app in its library too, `refused` that the person said no to the system.
 */
export type InstallOutcome = 'installed' | 'addedToSteam' | 'missingInSteam' | 'refused' | 'failed';

/** What follows the installer's window: the installed app, this copy as it is, or nothing. */
export type InstallerEnd = 'open' | 'openOnce' | 'close';

interface NativeInstaller extends TurboModule {
  getConstants(): { readonly isInstaller: boolean; readonly canOpenOnce: boolean };
  install(): Promise<InstallOutcome>;
  finish(end: InstallerEnd): void;
}

const native = TurboModuleRegistry.get<NativeInstaller>('AppInstaller');

/**
 * What the component named in the `installer` setting of a computer drives: it runs alone, in
 * a small window of its own, before the app is on the computer.
 */
export const AppInstaller = {
  /** Whether this is the installer's window, and not the app. */
  get isInstaller(): boolean {
    return native?.getConstants().isInstaller ?? false;
  },
  /** Whether the app can also be opened without being installed. */
  get canOpenOnce(): boolean {
    return native?.getConstants().canOpenOnce ?? false;
  },
  /** Puts the app on the computer. Never rejects: what went wrong is the outcome. */
  async install(): Promise<InstallOutcome> {
    return native === null ? 'failed' : native.install();
  },
  /** Closes the installer's window. */
  finish(end: InstallerEnd): void {
    native?.finish(end);
  },
};
