# An app for a Steam Deck or another Linux computer

`rn-linux` builds your Expo TV app into one file that a Steam Deck, a Steam
Machine or any recent x86-64 Linux computer runs, natively: the runtime of
react-native-webos, with Hermes and Fabric, drawn by Skia on the computer's GPU,
and a video player of its own that decodes on the GPU too. No browser and no
Electron.

The app fills the screen, or opens in a window on a desktop when you ask for one.
It follows a controller, a keyboard, a touch screen or a mouse, and `Platform.OS`
is `'linux'` with `Platform.isTV` true.

## Set up

With `@kromatv/react-native-tv`, `withTV` in `metro.config.js` already covers
`linux`. With this package alone:

```js
const { withLinux } = require('@kromatv/react-native-webos/linux/metro');

module.exports = withLinux(getDefaultConfig(__dirname));
```

Then add the settings to `app.json`:

```json
{
  "expo": {
    "plugins": [
      ["@kromatv/react-native-webos/linux/plugin", { "package": "com.example.myapp" }]
    ]
  }
}
```

## Settings

| Field | What | Default |
|---|---|---|
| `package` | the app id: its data directory and its menu entry are named after it | required |
| `title` | the app's name: letters, digits, spaces and `. + -` | `expo.name` |
| `version` | the version in the file's name and the feed | `expo.version` |
| `icon` | a square PNG | `expo.icon` |
| `locales` | the locales `Intl` formats in | those of a TV app |
| `window` | the app opens in a window on a desktop: `width`, `height`, `minWidth` and `minHeight` of it, in points; `{}` is 1280x800, no smaller than 960x600 | the app fills the screen |
| `installer` | `component`, `width` and `height` of a screen of yours that installs the app, see [The installer](installer.md) | a question of the desktop's |
| `updates` | the https address of the app's feed, see [Updates](#updates) | the app never updates itself |
| `steam` | pictures for the Steam library: `portrait` (600x900), `landscape` (920x430), `hero` (1920x620), `logo` (transparent) | none |

## Build

```sh
rn-linux run        # build the app and start it on this computer
rn-linux package    # build the file you publish
```

Both run on an x86-64 Linux computer, or in a container of one, Ubuntu 24.04 for
example. What they build runs from glibc 2.35 on: Ubuntu 22.04, Debian 12,
Fedora 36, SteamOS 3.8 and later. The first build names the packages the
computer lacks, compiles the video player and the runtime, and takes from 20
minutes to an hour; after that it rebuilds what changed.

`linux/release/` then holds all you publish:

| File | What |
|---|---|
| `<Title>-<version>-x86_64.AppImage` | the app |
| `latest.json` | the feed: its version, address, SHA-256 and size |
| `install-<Title>.sh` | downloads and installs the app from a terminal |

The last two are written when the app has an `updates` address. Upload all
three to the folder that address is in.

## Install

On a Steam Deck, in Desktop Mode: download the AppImage with the browser, open
it, then choose Launch and Continue. It asks whether to install the app, with a
screen of yours when it has an [`installer`](installer.md). Install
puts it in `~/Applications`, gives it a menu entry, adds it to the Steam library
with its pictures, and chooses the gamepad layout. The app is then in Game Mode,
under Non-Steam.

From a terminal, `<Title>.AppImage --install` does the same with no question, and
`--uninstall` takes the app off. The Remove action of its menu entry does
too. What the app keeps for its user stays in `~/.local/share/<package>`.

What the installed app writes goes to `~/.local/state/<package>`: `log.txt` for
the last start and `log.previous.txt` for the one before. The Logs action of its
menu entry opens that folder, for a user who reports a problem. The logs hold no
letter that was typed, and an address in them stops at its question mark, since
what follows may be a key.

If the buttons do nothing in Game Mode, open the controller settings of the app
and choose the "Gamepad" template.

## Updates

An installed app reads its feed each time it starts. When the feed names another
file than the one installed, the app downloads it while it runs, checks its
SHA-256, and starts it the next time. A file that was not installed never
updates itself.

## Keys

| Controller | Keyboard | Event |
|---|---|---|
| D-pad, left stick | arrows | `up`, `down`, `left`, `right` |
| A | Enter | `select` |
| B, View | Escape | Back |
| X, Menu | Space, F7, the play key | `playPause` |
| | F11, Alt and Enter | with `window`: full screen, and back |
| L1, L2 | | `rewind` |
| R1, R2 | | `fastForward` |

Space and E are A and B in an app Steam started: its layout for a keyboard types
them for these buttons. What the owner types where no text field has the
keyboard reaches the app too: [Typing](windows.md#typing).

With `window`, the app opens where its owner left it, at the size it had, full
screen included, and Back on its first screen leaves full screen where it would
end the app. In Game Mode it always fills the screen.

## Video

`expo-video` plays through an mpv library built with the app, from pinned
sources and with only what the LGPL covers: Matroska, MP4, HLS and more, H.264,
HEVC, AV1 and VP9 on the GPU, all common sounds, and the subtitle tracks inside
a file. The licences of all it holds are in the app under `usr/share/licenses`.
Dolby Vision profiles 7 and 8 play as the HDR10 or SDR picture inside them;
profile 5 has none, and plays with wrong colours.

To replace the library in an app you received, run the file with
`--appimage-extract`, put yours at `usr/lib/libmpv.so.2`, and start `AppRun`.

### What plays

The desktop finds the film over MPRIS, and shows it with its picture and its
buttons where it shows what plays: GNOME among the notifications, KDE Plasma in
its panel. The media keys of a keyboard, and the buttons of headphones, move it
from there whichever window is in front. A player asks for
it as on a phone:

```ts
player.showNowPlayingNotification = true;
player.replace({ uri, metadata: { title, artist, artwork } });
```

`artwork` is the address of a picture. The panel empties when the player is
released, or once `showNowPlayingNotification` is `false`.

### Picture in picture

`startPictureInPicture()` of a `VideoView` moves the film into a small window
above the others, and `isPictureInPictureSupported()` says so beforehand:
an app that fills the screen has none. The
window is dragged by its middle and resized by its corners. With the pointer on
it, it has a button to play or pause, one to close it, which pauses the film
first, and one to go back to the app, as a double click does. As on a phone,
`onPictureInPictureStop` tells them apart by `player.playing`. The view stays
black meanwhile, and has to stay mounted.

On Wayland only the owner of the desktop puts a window above the others, from
its menu.
