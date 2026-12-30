# An app for the Mac

`rn-macos` builds your Expo TV app into a native Mac app and its disk image: the
runtime of react-native-webos, with Hermes and Fabric, drawn by Skia through
Metal, and a video player of its own that decodes on the media engine of the
chip. No browser, no WKWebView and no Electron.

The app opens in a window, follows a keyboard, a trackpad, a mouse or a
controller, and `Platform.OS` is `'macos'` with `Platform.isTV` true. It runs on
macOS 14 and later, on Apple silicon.

## Set up

With `@kromatv/react-native-tv`, `withTV` in `metro.config.js` already covers
`macos`. With this package alone:

```js
const { withMacos } = require('@kromatv/react-native-webos/macos/metro');

module.exports = withMacos(getDefaultConfig(__dirname));
```

Then add the settings to `app.json`:

```json
{
  "expo": {
    "plugins": [
      ["@kromatv/react-native-webos/macos/plugin", { "package": "com.example.myapp" }]
    ]
  }
}
```

A file of yours named `screen.macos.tsx` replaces `screen.tsx` in the bundle for
the Mac. One inside a library does not: libraries write those for
react-native-macos, whose native views are not here.

## Settings

| Field | What | Default |
|---|---|---|
| `package` | the app's bundle identifier: its data directory is named after it | required |
| `title` | the app's name: letters, digits, spaces and `. + -` | `expo.name` |
| `version` | the version in the file's name and the app | `expo.version` |
| `icon` | a square PNG, 1024 pixels for a sharp one, drawn as it is: give it the shape and the margins of a Mac icon | `expo.icon` |
| `locales` | the locales `Intl` formats in | those of a TV app |
| `window` | `width`, `height`, `minWidth` and `minHeight` of the window, in points | 1280x800, no smaller than 960x600 |
| `installer` | `component`, `width` and `height` of a screen of yours that installs the app, see [The installer](installer.md) | the disk image shows its two icons |
| `updates` | `feed`, the https address the app reads, and `publicKey`, see [Updates](#updates) | the app never updates itself |
| `infoPlist` | what goes in the app's `Info.plist` beside what the build writes | nothing |

An app that talks to a server on the same network says why, or macOS asks for
its user without a reason:

```json
"infoPlist": { "NSLocalNetworkUsageDescription": "To find your server on this network." }
```

## Build

```sh
rn-macos package          # build the app and its disk image
rn-macos build-runtime    # compile the program only
```

Both run on a Mac with Apple silicon, with Xcode's command line tools and
Homebrew's `cmake`, `ninja`, `meson`, `pkgconf` and `ccache`. The first build
compiles the video player and the runtime, and takes from 20 minutes to an hour;
after that it rebuilds what changed.

`macos/release/` then holds `<Title>.app`, and `<Title>-<version>-arm64.dmg` with
the app and a link to the Applications folder.

## Signing

The build signs the app with no name on it, which is enough for the Mac that
built it. Anywhere else macOS refuses it until you sign it with your Developer ID
and Apple has checked it:

```sh
APP="macos/release/My App.app"
IDENTITY="Developer ID Application: Example (TEAMID1234)"
codesign --force --options runtime --timestamp --sign "$IDENTITY" "$APP"/Contents/Frameworks/*.dylib
codesign --force --options runtime --timestamp --sign "$IDENTITY" "$APP"
ditto -c -k --keepParent "$APP" app.zip
xcrun notarytool submit app.zip --keychain-profile example --wait
xcrun stapler staple "$APP"
```

The libraries come first, since the signature of the app covers theirs. The app
needs no entitlement: Hermes runs bytecode and compiles nothing at run time. Make
the disk image again from the signed app, and sign and notarize it the same way.

## Updates

An app with `updates` looks for a newer version ten seconds after it starts and
every six hours. It downloads it while it runs, checks who signed it, and puts it
in its own place once its owner quits it, in one step: there is a whole app there
at any moment. When the Mac was shut down before that, the next start installs it
first.

It stays as it is where its user cannot replace it, such as on its disk image or
in an Applications folder they may not write.

An update is the signed app in a `.tar.gz`, with a signature of
[minisign](https://jedisct1.github.io/minisign/):

```sh
COPYFILE_DISABLE=1 tar -czf My-App-1.3.0.app.tar.gz -C macos/release "My App.app"
minisign -S -s app.key -m My-App-1.3.0.app.tar.gz -t "$(printf 'file:My-App\tversion:1.3.0')"
base64 < My-App-1.3.0.app.tar.gz.minisig
```

The key, the `updates` setting, the order of versions and the feed are those of
[an app for Windows](windows.md#updates). In the feed the Mac is
`darwin-aarch64`, so one feed can serve both:

```json
{
  "version": "1.3.0",
  "platforms": {
    "darwin-aarch64": {
      "url": "https://example.com/mac/My-App-1.3.0.app.tar.gz",
      "signature": "dW50cnVzdGVkIGNvbW1lbnQ6..."
    }
  }
}
```

These are the files of [Tauri's updater](https://v2.tauri.app/plugin/updater/#static-json-file)
too. An app made with Tauri updates into this one when both have the same name
and the same key: offer the new one in the same feed. What the old app kept for
its user stays on the Mac, and the new app does not read it.

## Files

The app keeps its data in `~/Library/Application Support/<package>`, where
`logs/log.txt` is what the last start wrote and `logs/log.previous.txt` the one
before. The logs hold no letter that was typed, and an address in them stops at
its question mark, since what follows may be a key.

## Keys

| Keyboard | Controller | Event |
|---|---|---|
| arrows | D-pad, left stick | `up`, `down`, `left`, `right` |
| Return | A | `select` |
| Escape | B, View | Back; on the app's first screen, out of full screen |
| Space, F7, the play key | X, Menu | `playPause` |
| | L1, L2 | `rewind` |
| | R1, R2 | `fastForward` |
| Control, Command and F; the green button | | full screen, and back to the window |
| Command and W, Command and Q | | close the window, which quits the app |

The window opens where its owner left it, at the size it had. Its title bar is
dark, as the app says it is, until `Appearance.setColorScheme('light')`. What is
typed with no field on the screen comes as `keyPress`, as on
[Windows](windows.md#typing): Option writes the third character of a key, and
Command and Control make a shortcut, which sends none.

## Video

`expo-video` plays through an mpv library built with the app, from pinned
sources and with only what the LGPL covers: Matroska, MP4, HLS and more, H.264,
HEVC, VP9 and AV1 on the media engine where the chip has one for it, all common
sounds, and the subtitle tracks inside a file. The licences of all it holds are
in the app, under `Contents/Resources/licenses`. To replace the library, put
yours at `Contents/Frameworks/libmpv.2.dylib` and sign the app again.

### What plays

The film is in Now Playing, in Control Center and the menu bar, with its picture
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

It follows its owner from desktop to desktop, and over an app in full screen.
