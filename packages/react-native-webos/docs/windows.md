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
| `updates` | `feed`, the https address the app reads, and `publicKey`, see [Updates](#updates) | the app never updates itself |
| `installer` | `component`, `width` and `height` of a screen of yours that installs the app, see [The installer](installer.md) | the app installs with no window |
| `msi` | `upgradeCode`, for a second installer that a company's tools take, see [The .msi](#the-msi) | none |
| `replaces` | the app this one takes the place of, see [Take the place of another app](#take-the-place-of-another-app) | none |

## Build

```sh
rn-windows package          # build the installer you publish
rn-windows build-runtime    # compile the program only
```

Both run on an x86-64 Linux computer, in a container of one or in WSL. The first
build names the packages the computer lacks, downloads the compiler for
Windows, compiles the video player and the runtime, and takes from 20 minutes to
an hour; after that it rebuilds what changed.

`windows/release/` then holds what you publish: `<Title>-<version>-x64-setup.exe`,
and `<Title>-<version>-x64.msi` with the `msi` setting.

## Install

Open the installer: it asks nothing, needs no administrator, puts the app in
`%LOCALAPPDATA%\Programs\<Title>` with a shortcut in the Start menu and one on
the desktop, and starts it. Opened again with a newer version, it closes the app
and replaces it, and leaves the shortcuts as their owner has them.

`/S` installs without a window, and `/S /R` starts the app afterwards, as `/S`
alone does when it had to close it. A new version is unpacked before the app is
closed, so one that cannot be leaves the app as it was. The app is
removed from Windows' settings, under Installed apps. What it keeps for its user
stays in `%LOCALAPPDATA%\<package>`, where `logs\log.txt` is what the last start
wrote and `logs\log.previous.txt` the one before. The logs hold no letter that
was typed, and an address in them stops at its question mark, since what follows
may be a key.

With the [`installer`](installer.md) setting, a person who opens it sees your
screen, and nothing is installed before that screen asks.

Windows warns about an installer nobody signed. Sign it after the build, with
your own certificate.

### The .msi

A company installs its programs with Windows Installer. For that, give the app an
`upgradeCode`, a GUID by which Windows knows its versions from one another. Make
it once with `uuidgen | tr a-f A-F` and never change it:

```json
"msi": { "upgradeCode": "6F0B1C52-3A7E-4D0C-9B1F-2D5E8A7C4410" }
```

```bat
msiexec /i My-App-1.3.0-x64.msi /qn
msiexec /x My-App-1.3.0-x64.msi /qn
```

It installs the app for every user of the computer, in `%ProgramFiles%\<Title>`,
so Windows asks for an administrator. Any other version of the app that came as an
`.msi` leaves first, a later one too. The app does not update itself there: what
installed it does.

The `.exe` takes the place of an `.msi` with the same `upgradeCode`, one of an
earlier app included, and Windows then asks for an administrator to remove it.

## Updates

An installed app with `updates` looks for a newer version ten seconds after it
starts and every six hours. It downloads the installer while it runs, checks who
signed it, and installs it once its owner closes it, in a few seconds and with no
window. When the computer was shut down before that, the next start installs it
first.

The signature is one of [minisign](https://jedisct1.github.io/minisign/). Make a
key once, and keep `app.key` secret: whoever has it can put a program on every
computer that has your app.

```sh
minisign -G -E -p app.pub -s app.key
```

`-E` asks for an Ed25519 key, the kind the app reads. A minisign older than 2.0
makes no other and does not know the option: leave it out there.

The last line of `app.pub` is the `publicKey` of the app:

```json
["@kromatv/react-native-webos/windows/plugin", {
  "package": "com.example.myapp",
  "updates": {
    "feed": "https://example.com/windows/latest.json",
    "publicKey": "RWRLVL34s6tnGz4IOevd5CSXjNGS2C04nnT6HU5nlUPWC9H2SXdIYqvC"
  }
}]
```

For each release, sign the installer, after any certificate of yours is on it:

```sh
minisign -S -s app.key -m My-App-1.3.0-x64-setup.exe -t "$(printf 'file:My-App\tversion:1.3.0')"
base64 -w0 My-App-1.3.0-x64-setup.exe.minisig
```

Then upload the installer, and the feed last, with what the second command
printed as `signature`:

```json
{
  "version": "1.3.0",
  "platforms": {
    "windows-x86_64": {
      "url": "https://example.com/windows/My-App-1.3.0-x64-setup.exe",
      "signature": "dW50cnVzdGVkIGNvbW1lbnQ6..."
    }
  }
}
```

The app takes a version that is newer than its own as
[semver.org](https://semver.org) orders them, so `1.3.0-beta.2` comes before
`1.3.0`. When the comment signed with `-t` names a version, as above, the app
refuses the file under any other: nobody can offer an old release as a new one.

The feed and the signature are those of
[Tauri's updater](https://v2.tauri.app/plugin/updater/#static-json-file), so
what signs and publishes a Tauri app does it for this one, `tauri signer` and its
key included. What stays in the log is one line that starts with "No update" when
the feed cannot be read or a file is refused.

## Take the place of another app

When your users have an earlier app of yours, made with Tauri or anything else
whose installer is NSIS's, `replaces` names it, and the first install of the new
app removes it. The name is that of its key under
`HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Uninstall`, which is
the `productName` of a Tauri app:

```json
["@kromatv/react-native-webos/windows/plugin", {
  "package": "com.example.myapp",
  "replaces": "My App"
}]
```

An app made with Tauri then updates into the new one: sign the new installer with
the same key and offer it in the same feed. What the old app kept for its user
stays on the computer, and the new app does not read it.

## Keys

| Keyboard | Controller | Event |
|---|---|---|
| arrows | D-pad, left stick | `up`, `down`, `left`, `right` |
| Enter | A | `select` |
| Escape | B, View | Back; on the app's first screen, out of full screen |
| Space, F7, the play key | X, Menu | `playPause` |
| | L1, L2 | `rewind` |
| | R1, R2 | `fastForward` |
| F11, Alt and Enter | | full screen, and back to the window |

The window opens where its owner left it, at the size it had. Its title bar
is dark, as the app says it is, until `Appearance.setColorScheme('light')`.

### Typing

A text field takes what its owner types. With no field on the screen, such as
where the app draws its own keyboard for a remote, each character comes to
`useTVEventHandler` as a `keyPress` event, with the character or `Backspace` in
`key`:

```tsx
useTVEventHandler((event) => {
  if (event.eventType === 'keyPress' && 'key' in event) type(event.key);
});
```

A shortcut, such as one with Ctrl, sends none. Space, Backspace and the digits
also send the event of the remote's key they stand for.

## Video

`expo-video` plays through an mpv library built with the app, from pinned
sources and with only what the LGPL covers: Matroska, MP4, HLS and more, H.264,
HEVC, AV1 and VP9 on the graphics card, all common sounds, and the subtitle
tracks inside a file. The licences of all it holds are beside the app, under
`licenses`. To replace the library, put yours at `libmpv-2.dll`.

Dolby Vision profiles 7 and 8 play as the HDR10 or SDR picture inside them;
profile 5 has none, and plays with wrong colours.

### What plays

The film is in Windows' own media controls, beside the volume, with its picture
and its buttons. The media keys of a keyboard, and the buttons of headphones,
move it from there whichever window is in front. A player asks for
it as on a phone:

```ts
player.showNowPlayingNotification = true;
player.replace({ uri, metadata: { title, artist, artwork } });
```

`artwork` is the address of a picture. The panel empties when the player is
released, or once `showNowPlayingNotification` is `false`.

### Picture in picture

`startPictureInPicture()` of a `VideoView` moves the film into a small window
above the others, and `isPictureInPictureSupported()` says so beforehand. The
window is dragged by its middle and resized by its corners. With the pointer on
it, it has a button to play or pause, one to close it, which pauses the film
first, and one to go back to the app, as a double click does. As on a phone,
`onPictureInPictureStop` tells them apart by `player.playing`. The view stays
black meanwhile, and has to stay mounted.
