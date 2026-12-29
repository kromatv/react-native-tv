import { checkPluginProps } from '../computer/computer-settings.ts';
import { WINDOWS_PLUGIN } from './windows-settings.ts';

/**
 * The config plugin of the `windows` platform. Its props are the app's Windows
 * settings; it changes nothing in the config, since Expo generates no Windows
 * project.
 */
export default function withReactNativeWindows<Config>(config: Config, props?: unknown): Config {
  checkPluginProps(WINDOWS_PLUGIN, props);
  return config;
}
