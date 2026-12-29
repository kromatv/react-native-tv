# An app for Windows

`rn-windows` builds your Expo TV app into a native Windows program and its
installer: the runtime of react-native-webos, with Hermes and Fabric, drawn by
Skia through Direct3D 11, and a video player of its own that decodes on the
graphics card. No browser, no WebView2 and no Electron.

The app opens in a window, follows a keyboard, a mouse, a touch screen or a
controller, and `Platform.OS` is `'windows'` with `Platform.isTV` true. It runs
on Windows 10 and 11, on x86-64.

## Set up

With `@kromatv/react-native-tv`, `withTV` in `metro.config.js` already covers
`windows`. With this package alone:

```js
const { withWindows } = require('@kromatv/react-native-webos/windows/metro');

module.exports = withWindows(getDefaultConfig(__dirname));
```

Then add the settings to `app.json`:

```json
{
  "expo": {
    "plugins": [
      ["@kromatv/react-native-webos/windows/plugin", { "package": "com.example.myapp" }]
    ]
  }
}
```

A file of yours named `screen.windows.tsx` replaces `screen.tsx` in the Windows
bundle. One inside a library does not: libraries write those for
react-native-windows, whose native views are not here.

## Settings

| Field | What | Default |
|---|---|---|
| `package` | the app id: its data directory is named after it | required |
| `title` | the app's name: letters, digits, spaces and `. + -` | `expo.name` |
| `version` | the version in the file's name and the program | `expo.version` |
| `icon` | a square PNG, 256 pixels or more | `expo.icon` |
| `locales` | the locales `Intl` formats in | those of a TV app |
| `window` | `width`, `height`, `minWidth` and `minHeight` of the window, in points | 1280x800, no smaller than 960x600 |

## Build

```sh
rn-windows package          # build the installer you publish
rn-windows build-runtime    # compile the program only
```

Both run on an x86-64 Linux computer, in a container of one or in WSL. The first
build names the packages the computer lacks, downloads the compiler for
Windows, compiles the video player and the runtime, and takes from 20 minutes to
an hour; after that it rebuilds what changed.

`windows/release/` then holds what you publish: `<Title>-<version>-x64-setup.exe`.

## Install

Open the installer: it asks nothing, needs no administrator, puts the app in
`%LOCALAPPDATA%\Programs\<Title>` with a shortcut in the Start menu and one on
the desktop, and starts it. Opened again with a newer version, it closes the app
and replaces it, and leaves the shortcuts as their owner has them.

`/S` installs without a window, and `/S /R` starts the app afterwards. The app is
removed from Windows' settings, under Installed apps. What it keeps for its user
stays in `%LOCALAPPDATA%\<package>`, where `logs\log.txt` is what the last start
wrote and `logs\log.previous.txt` the one before.

Windows warns about an installer nobody signed. Sign it after the build, with
your own certificate.

## Keys

| Keyboard | Controller | Event |
|---|---|---|
| arrows | D-pad, left stick | `up`, `down`, `left`, `right` |
| Enter | A | `select` |
| Escape | B, View | Back |
| Space, F7, the play key | X, Menu | `playPause` |
| | L1, L2 | `rewind` |
| | R1, R2 | `fastForward` |
| F11, Alt and Enter | | full screen, and back to the window |

The window opens where its owner left it, at the size it had.

## Video

`expo-video` plays through an mpv library built with the app, from pinned
sources and with only what the LGPL covers: Matroska, MP4, HLS and more, H.264,
HEVC, AV1 and VP9 on the graphics card, all common sounds, and the subtitle
tracks inside a file. The licences of all it holds are beside the app, under
`licenses`. To replace the library, put yours at `libmpv-2.dll`.

Dolby Vision profiles 7 and 8 play as the HDR10 or SDR picture inside them;
profile 5 has none, and plays with wrong colours.
