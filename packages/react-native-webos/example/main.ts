import { registerRootComponent } from 'expo';
import { AppRegistry } from 'react-native';
import { App } from './src/app.tsx';
import { Installer } from './src/installer.tsx';

AppRegistry.registerComponent('installer', () => Installer);
registerRootComponent(App);
