import { LINUX_PLUGIN, linuxSettingsIssues } from './linux-settings.ts';

/**
 * The config plugin of the `linux` platform. Its props are the app's Linux
 * settings, checked here so `expo config` and `expo start` report a mistake;
 * it changes nothing in the config, since Expo generates no Linux project.
 */
export default function withReactNativeLinux<Config>(config: Config, props?: unknown): Config {
  if (props === undefined) return config;
  const issues = linuxSettingsIssues(props);
  if (issues !== null) throw new Error(`Invalid ${LINUX_PLUGIN} props:\n${issues}`);
  return config;
}
