# Steam Deck and Linux computers

What the `linux` platform builds on: SteamOS, Steam's library and controller
layouts, gamescope, and the parts of a Linux system an app may count on. Read
it before touching `src/linux/`, `runtime/linux/`, or what `RN_WEBOS_COMPUTER`
turns on in `runtime/`.

SteamOS's packages are public at
[steamdeck-packages.steamos.cloud](https://steamdeck-packages.steamos.cloud/archlinux-mirror/)
(repositories `jupiter-3.8`, `holo-3.8`, `core-3.8`, `extra-3.8`), and so is the
Steam client a Deck runs, named by the manifest
`https://client-update.steamstatic.com/steam_client_steamdeck_stable_ubuntu12`.
"Read" below means read in those files on 2026-12-29: SteamOS 3.8 with
gamescope 3.16.23.6, and the client of version 1792618285.

Nothing here is verified on a Deck until a row says so.

## 1. The machine

| Fact | How it is known |
|---|---|
| The screen is 1280x800, 7 inches on the LCD model and 7.4 on the OLED one; a dock drives a television up to 4K | documented, [steamdeck.com/tech](https://www.steamdeck.com/en/tech) |
| The firmware's `product_name` is `Jupiter` on a Deck, `Galileo` on a Deck OLED and `Fremont` on a Steam Machine; `sys_vendor` is `Valve` | read, SteamOS's `gamescope-session` tells the machines apart by the board's name, which is the same word |
| `/etc/os-release` says `NAME="SteamOS"`, `ID=steamos` | read, package `filesystem` |
| `/usr` is read only and an update replaces it: an app belongs in the home directory | documented, [Valve's desktop mode FAQ](https://help.steampowered.com/en/faqs/view/671A-4453-E8D2-323C) |

## 2. What the system always has

Plasma's `plasma-workspace` depends on `kpipewire`, which depends on libva,
FFmpeg, libdrm and Mesa, so each is there in both modes. `curl`, `python3`,
`sha256sum`, `fusermount3`, `kdialog` and `konsole` are there too, and libei
1.x comes with gamescope (all read from the packages' dependencies).

An app must not link SteamOS's libmpv or FFmpeg: SteamOS has the FFmpeg of its
base, whose major version changes with it.

| Our library needs | Version symbols |
|---|---|
| glibc | 2.35, whatever newer glibc it is built with: `runtime/linux/older_glibc.c` holds the calls of later versions. SteamOS 3.8 has 2.41, 3.9 has 2.43 |
| libva | 2.x, `libva.so.2` and `libva-drm.so.2` |
| PulseAudio's client | `libpulse.so.0`, which PipeWire answers |

A file opened in Dolphin (KDE Frameworks 6.16 on SteamOS 3.8): for an AppImage
without the execute bit, a dialog offers Launch, then a warning offers Continue,
which sets the bit and starts it
([`openurljob.cpp`](https://github.com/KDE/kio/blob/v6.16.0/src/gui/openurljob.cpp),
`handleBinariesHelper`). Firefox saves a `.desktop` file as `.desktop.download`,
which nothing opens, so a desktop entry is no installer
([`nsExternalHelperAppService.cpp`](https://github.com/mozilla-firefox/firefox/blob/main/uriloader/exthandler/nsExternalHelperAppService.cpp),
`downloadSuffix`).

## 3. Steam's library

| Fact | How it is known |
|---|---|
| A program joins the library as a "non-Steam game". SteamOS's own `steamos-add-to-steam` does it by creating `/tmp/addnonsteamgamefile` and running `steam steam://addnonsteamgame/<path, percent encoded>`; it takes a desktop entry, an AppImage or a script | read, package `steamdeck-kde-presets` 3.8.6; `steamui.so` has both names |
| Steam keeps its shortcuts in memory and writes `userdata/<account>/config/shortcuts.vdf`, a binary KeyValues map `shortcuts`, one entry each, with `appid`, `AppName`, `Exe`, `StartDir`, `ShortcutPath`, `LaunchOptions`. A file changed while Steam runs is lost | read, `steamui.so`; the format is [Valve's KeyValues](https://developer.valvesoftware.com/wiki/KeyValues) in its binary form |
| Pictures of a shortcut are `userdata/<account>/config/grid/<appid>` followed by `p.png` (portrait, 600x900), `.png` (landscape, 920x430), `_hero.png` (1920x620) and `_logo.png` | read, `steamui.so` and the client's JavaScript; the sizes are [Steamworks' library assets](https://partner.steamgames.com/doc/store/assets/libraryassets) |
| Steam starts a program with its own libraries first in `LD_LIBRARY_PATH`, and keeps the system's value in `SYSTEM_LD_LIBRARY_PATH` | read, `steam.sh`, whose own idiom to start a program of the system is `LD_LIBRARY_PATH="${SYSTEM_LD_LIBRARY_PATH-${LD_LIBRARY_PATH}}"` |
| Steam shows a shortcut as running until every process it started has ended | read, the client's `ubuntu12_32/reaper` |

## 4. Buttons

Steam reads the Deck's controls itself and gives a program what the shortcut's
controller layout says.

| Fact | How it is known |
|---|---|
| With the layout `controller_neptune_gamepad_joystick.vdf` ("Gamepad") a program sees an Xbox controller, which SDL opens as a gamepad | read, `controller_base/templates` |
| With `controller_neptune_wasd.vdf` ("Keyboard (WASD) and Mouse") the D-pad types the arrows, A types Space, B types E and Menu types Escape | read, same folder |
| The layout an owner chose for a title without a Steam app id is an entry of `steamapps/common/Steam Controller Configs/<account>/config/configset_controller_neptune.vdf`: `controller_config`, then the title in lower case without punctuation, then `template` or `workshop` | read, `steamui.so` |
| Steam names the title it starts in `SteamGameId`, "not always" | read, [Proton](https://github.com/ValveSoftware/Proton/blob/proton_9.0/proton) |
| In Desktop Mode, Steam's desktop layout types the arrows, Enter for A and Escape for B, beside the controller itself | read, `desktop_neptune.vdf` |

## 5. Gamescope

| Fact | How it is known |
|---|---|
| Game Mode runs one X11 or Wayland window full screen under gamescope, which sets `GAMESCOPE_WAYLAND_DISPLAY` for the programs it starts | read, gamescope's binary; [source](https://github.com/ValveSoftware/gamescope) |
| Steam dims the screen after the seconds in `idle_backlight_dim_battery_seconds` and `idle_backlight_dim_ac_seconds`, counted from the last input gamescope reports in `GAMESCOPE_INPUT_COUNTER`. No idle inhibitor of X11, Wayland or D-Bus reaches it | read, the client's JavaScript and gamescope's source |
| gamescope takes emulated input through libei on the socket `<GAMESCOPE_WAYLAND_DISPLAY>-ei`, which `LIBEI_SOCKET` names, and counts it as input | read, gamescope's binary holds `%s-ei` and `LIBEI_SOCKET` |

## 6. Sleep

The power button suspends the computer. Nothing tells a program: it stops and
goes on. `CLOCK_BOOTTIME` counts the time asleep and `CLOCK_MONOTONIC` does
not, so their difference grows by the length of the sleep
([clock_gettime(2)](https://man7.org/linux/man-pages/man2/clock_gettime.2.html)).

## 7. What plays

| Fact | How it is known |
|---|---|
| A desktop finds a player by its name on the session bus, `org.mpris.MediaPlayer2.` and the player's own, with a second copy's number after it. The object `/org/mpris/MediaPlayer2` has the interfaces `org.mpris.MediaPlayer2` and `org.mpris.MediaPlayer2.Player` | documented, [MPRIS 2.2](https://specifications.freedesktop.org/mpris-spec/latest/) |
| Times are in microseconds. `Position` moves by itself at `Rate` while `PlaybackStatus` is `Playing`, and its changes are never announced: `Seeked` tells a jump | documented, [the player's interface](https://specifications.freedesktop.org/mpris-spec/latest/Player_Interface.html) |
| `SetPosition` names the film by its `mpris:trackid`, a path that no other film has, and is ignored when that is not the one that plays | documented, the same |
| GNOME shows a player whose `CanPlay` is true, by the name and icon of its `DesktopEntry`, and drops it when its name leaves the bus | read, [`mpris.js`](https://github.com/GNOME/gnome-shell/blob/main/js/ui/mpris.js) |
| libdbus answers a call no filter takes with the error `UnknownMethod`, and `Ping` by itself | read, [`dbus-connection.c`](https://gitlab.freedesktop.org/dbus/dbus/-/blob/main/dbus/dbus-connection.c), `dbus_connection_dispatch` |

## 8. What this means for this package

- The app is one AppImage in `~/Applications`, which no system update touches,
  with its own libmpv and C++ library inside, and the system's driver, libva and
  sound server.
- The AppImage installs itself: it asks Steam to add it, waits for the shortcut,
  then writes its pictures and the gamepad layout. It never writes
  `shortcuts.vdf`.
- `AppRun` puts the system's libraries back in front before it starts the app.
- The update script ends with the app, or Steam shows the app as running.
- `GamepadInput` reads the controller, and `ComputerKeys` takes Space and E too
  in an app Steam started, for an owner who kept the keyboard layout.
- `GameModeAwake` presses a key no keyboard has through libei while the app
  holds the screen on.
- `SuspendWatch` compares the two clocks once a second.
- mpv's render API draws with its OpenGL renderer, which leaves out the reshaping
  of Dolby Vision and shows the base picture (`mp_image_params_restore_dovi_mapping`
  in [`video.c`](https://github.com/mpv-player/mpv/blob/master/video/out/gpu/video.c)).
  Profile 5 has no base picture, so its colours are wrong.

## Open questions

- Whether Steam picks up the controller layout before it next starts.
- The least a film costs the battery: decoding is the GPU's, drawing is Skia's.
