import { checkPluginProps } from '../computer/computer-settings.ts';
import { LINUX_PLUGIN } from './linux-settings.ts';

/**
 * The config plugin of the `linux` platform. Its props are the app's Linux
 * settings; it changes nothing in the config, since Expo generates no Linux
 * project.
 */
export default function withReactNativeLinux<Config>(config: Config, props?: unknown): Config {
  checkPluginProps(LINUX_PLUGIN, props);
  return config;
}
