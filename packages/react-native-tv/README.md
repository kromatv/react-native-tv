<p align="center">
  <img alt="react-native-tv" src="https://raw.githubusercontent.com/kromatv/react-native-tv/main/docs/readme/wordmark.svg" width="400">
</p>

<p align="center">
  One React Native app, on Apple TV, Android TV, Samsung Tizen and LG webOS.
</p>

<p align="center">
  <a href="https://www.npmjs.com/package/@kromatv/react-native-tv"><img alt="npm" src="https://img.shields.io/npm/v/@kromatv/react-native-tv?label=npm&color=ff5212"></a>
  <a href="https://github.com/kromatv/react-native-tv/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/kromatv/react-native-tv/actions/workflows/ci.yml/badge.svg?branch=main"></a>
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-6fa08b"></a>
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/kromatv/react-native-tv/main/docs/readme/hero-night.webp">
    <img alt="Four televisions on stands marked Android TV, webOS, Tizen and tvOS. All four show the same app, with the same tile in focus, and one remote lies in front of them" src="https://raw.githubusercontent.com/kromatv/react-native-tv/main/docs/readme/hero-day.webp" width="100%">
  </picture>
</p>

<p align="center">
  <a href="https://kroma.tv"><img alt="Made and maintained by KROMA" src="https://raw.githubusercontent.com/kromatv/react-native-tv/main/docs/readme/made-by.svg" height="19"></a>
</p>

One setup for an Expo app on every TV. Apple TV and Android TV come from
[react-native-tvos](https://github.com/react-native-tvos/react-native-tvos),
Samsung Tizen from
[`@kromatv/react-native-tizen`](https://github.com/kromatv/react-native-tv/tree/main/packages/react-native-tizen)
and LG webOS from
[`@kromatv/react-native-webos`](https://github.com/kromatv/react-native-tv/tree/main/packages/react-native-webos).
The LG package also builds the app for computers: [Windows](https://github.com/kromatv/react-native-tv/blob/main/packages/react-native-webos/docs/windows.md),
[the Mac](https://github.com/kromatv/react-native-tv/blob/main/packages/react-native-webos/docs/macos.md),
and [Linux, a Steam Deck included](https://github.com/kromatv/react-native-tv/blob/main/packages/react-native-webos/docs/linux.md).
This package is the one dependency an app adds for all of them. It holds no
platform code: it brings the Samsung and LG packages and react-native-tvos'
config plugin, and sets them up together.

## Install

```sh
npm install @kromatv/react-native-tv
```

That is every TV: `@kromatv/react-native-tizen`,
`@kromatv/react-native-webos` and `@react-native-tvos/config-tv` come with it.
The app itself still runs on react-native-tvos, as an Apple TV or Android TV
app does. Building for a TV needs that platform's toolchain: the README of
each platform package says what to install.

An app that lists a platform package itself keeps its own copy, which is how
to pin a version.

## A platform's own API and commands

What one platform has and the others do not is imported under its name:

```ts
import { SmartHubPreview } from '@kromatv/react-native-tv/tizen/preview';
import { MicButton } from '@kromatv/react-native-tv/tizen/mic-button';
```

Each is the module of the same name in the platform package, here
`@kromatv/react-native-tizen/preview`, whose README documents it.

The command line of a platform is under its name too:

```sh
npx rn-tv tizen simulator run     # rn-tizen simulator run
npx rn-tv webos package           # rn-webos package
npx rn-tv linux package           # rn-linux package, for a Steam Deck and Linux computers
npx rn-tv windows package         # rn-windows package
npx rn-tv macos package           # rn-macos package
npx rn-tv tizen doctor
```

## One entry in `app.json`

```json
{
  "expo": {
    "plugins": [
      [
        "@kromatv/react-native-tv",
        {
          "package": "tv.example.app",
          "locales": ["fr", "en"],
          "tvos": { "androidTVRequired": true },
          "tizen": { "preview": { "refreshMinutes": 30 } }
        }
      ]
    ]
  }
}
```

| Key | Goes to |
|---|---|
| `package`, `version`, `icon`, `locales` | every TV platform package the app has |
| a platform's name: `tizen`, `webos`, `linux`, `windows`, `macos` | that platform's own props, over the shared ones |
| `tvos` | `@react-native-tvos/config-tv`, for Apple TV and Android TV, with `isTV` on, so no script needs `EXPO_TV=1` |

Each platform package still validates its own props, and its command reads
them as if the app had listed its plugin itself. A platform the app does list
itself keeps that entry.

The entry also sets Metro up. Expo is handed a Metro config that is the app's
own, or Expo's default when the app has none, with every TV platform added. An
app with this entry needs no change in `metro.config`, and none at all for TV.

## Metro, by hand

An app that does not list the plugin wraps its Metro config once:

```js
// metro.config.mjs
import { getDefaultConfig } from 'expo/metro-config';
import { withTV } from '@kromatv/react-native-tv/metro';

export default withTV(getDefaultConfig(import.meta.dirname));
```

`withTV` teaches Metro the platform of every TV platform package the app has,
and leaves alone a platform the config knows already. Calling it
in an app that also lists the plugin changes nothing.

## Run on a TV

```sh
npx rn-tv run:tizen --device 192.168.1.50
npx rn-tv run:webos --device 192.168.1.51
npx rn-tv platforms
```

`run:<platform>` is the platform's own `run`, with its own options:
`rn-tv run:tizen --help` prints the help of `rn-tizen run`. It is short for
`rn-tv tizen run`.

## The same commands in Expo CLI

Expo CLI has `run:ios` and `run:android` and no way for a package to add a
command. `rn-tv expo-patch` adds one, as a patch of `@expo/cli` that the app
commits:

```sh
npx rn-tv expo-patch
npx expo run:tizen --device 192.168.1.50
npx expo run:webos
npx expo run tizen
```

The patch is a few lines in the file that holds Expo's command table. They load
this package's commands when the app in the current directory depends on it,
and do nothing anywhere else. Expo's own commands are untouched, and
`npx expo --help` lists the new ones.

- With Bun, pnpm and Yarn 2 or later it is written with the package manager's
  own patch feature, and every install applies it. `rn-tv expo-patch` names the
  files to commit:

  | Manager | Patch file | Entry |
  |---|---|---|
  | Bun | `patches/@expo%2Fcli@<version>.patch` | `patchedDependencies` in `package.json` |
  | pnpm | `patches/@expo__cli@<version>.patch` | `patchedDependencies` in `pnpm-workspace.yaml` |
  | Yarn 2 and later | `.yarn/patches/@expo-cli-npm-<version>-<hash>.patch` | `resolutions` in `package.json` |

- npm and Yarn 1 have no patch feature. There `rn-tv expo-patch` writes the
  lines into the installed file and adds itself to the app's `postinstall`
  script, so an install puts them back. Commit `package.json`. In a workspace,
  an install from the root runs the root's `postinstall` only: run
  `rn-tv expo-patch` from the app after it.
- It belongs to one version of `@expo/cli`. After an Expo upgrade that changes
  it, run `rn-tv expo-patch` again: it removes the patch it wrote for the old
  version and writes the new one. Two managers need more:
  - pnpm refuses to install while a patch is for a version that is gone, so
    remove it before the upgrade: `pnpm patch-remove @expo/cli@<old version>`.
    `rn-tv expo-patch` prints that command.
  - npm runs no `postinstall` after `npm install <package>`, so an upgrade
    made that way leaves Expo CLI unpatched until the next `npm install` or
    `rn-tv expo-patch`.
- Without it nothing is lost: `rn-tv run:<platform>` does the same.

## One key in `expo start`

With this package in an app, `npx expo start` has one `t` for every TV:

| Key | Does |
|---|---|
| **t** | Opens the app where this project opened last. With nothing remembered, an app with one platform opens on that platform's TV used last, and an app with several asks |
| **shift+t** | Lists the TVs and simulators of every platform in one list, and opens the app on the one whose number you press; Esc cancels |

A platform package the app pins to a version from before it registered with
this package keeps its own `t`.

## What a platform package declares

A package is a TV platform when its `package.json` says so. One this package
does not bring joins by being a dependency of the app:

```json
{
  "bin": { "rn-webos": "dist/cli/main.js" },
  "reactNativeTvPlatform": {
    "metro": "./metro",
    "platform": "webos",
    "cli": "rn-webos"
  }
}
```

[`docs/platform-packages.md`](docs/platform-packages.md) has the contract.

## Not there yet

- `init` and `doctor` commands: an app is set up by hand, as above.
- `expo start --tizen` and the like, to open on a TV as the dev server starts.
- The Expo CLI patch on Windows, and with pnpm before 11: neither has been
  run.
- With npm or Yarn 1 in a workspace, the `postinstall` of the workspace root.
  `rn-tv expo-patch` adds itself to the app's script only.
