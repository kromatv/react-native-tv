# The installer of a computer app

By default the app installs with what its system offers: no window on Windows, a
question on Linux, the disk image of a Mac. With the `installer` setting it is a
React Native screen of yours instead, the same on the three: a small window with
no frame and round corners, drawn by the app itself before it is on the computer.

## Write it

Register a second component beside the app:

```tsx
import { AppInstaller } from '@kromatv/react-native-tv/webos/installer';
import { registerRootComponent } from 'expo';
import { AppRegistry } from 'react-native';

AppRegistry.registerComponent('installer', () => Installer);
registerRootComponent(App);
```

With this package alone, import it from `@kromatv/react-native-webos/installer`.
Then name the component in the settings of each computer:

```json
["@kromatv/react-native-webos/windows/plugin", {
  "package": "com.example.myapp",
  "installer": { "component": "installer", "width": 880, "height": 560 }
}]
```

`width` and `height` are the window's, in points, and what the screen is laid out
in: 880x560 unless you say otherwise, 1200x720 at most.

The screen decides what it shows and when. It has three things to call:

| | |
|---|---|
| `AppInstaller.install()` | puts the app on the computer, and resolves with `installed`, `addedToSteam`, `missingInSteam`, `refused` (the person said no to the system) or `failed` |
| `AppInstaller.finish(end)` | closes the window: `'open'` starts the installed app, `'openOnce'` this copy as it is, `'close'` nothing |
| `AppInstaller.canOpenOnce` | whether the app also runs without being installed: on Linux and on a Mac |

`AppInstaller.isInstaller` tells the two apart in code that both share. The
person drags the window by any part of it that cannot be pressed. A film does not
play in it on Windows, where the installer leaves the video player out until the
app is installed.

The example app has [one](../example/src/installer.tsx).

## When it shows

| System | It shows when a person | It does not |
|---|---|---|
| Windows | opens the `.exe` | under `/S`, nor for an update, one from Tauri's updater (`/P`) included |
| Windows | opens the `.msi` | under `/qn` or `/qb`, as a company's tools install it |
| Linux | opens an AppImage that is not installed | in Game Mode, under `--install`, nor without a display |
| Mac | opens the app from its disk image or from Downloads | from Applications or any other folder |

When the window cannot open, the installer goes on as it would without the
setting.
