import { checkPluginProps } from '../computer/computer-settings.ts';
import { MACOS_PLUGIN } from './macos-settings.ts';

/**
 * The config plugin of the `macos` platform. Its props are the app's Mac
 * settings; it changes nothing in the config, since Expo generates no Mac
 * project.
 */
export default function withReactNativeMacos<Config>(config: Config, props?: unknown): Config {
  checkPluginProps(MACOS_PLUGIN, props);
  return config;
}
