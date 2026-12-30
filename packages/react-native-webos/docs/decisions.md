# Design decisions

The choices react-native-webos is built on, why, and what each one commits the
code to. Change one only by changing this file in the same change. Facts behind
them are in [`reference/`](reference/README.md). The package is a port of
react-native-tizen: a decision that reads the same there is the same decision.

## A native executable in an `.ipk`, and no shell

A webOS native app is an ELF the app manager starts in a jail, named by `main`
in `appinfo.json`. The package's one executable, `react-native-webos`, holds
Hermes, React Native's C++ core, the host, Skia, SDL and ICU, and opens its own
window. Nothing loads it: where Samsung's store forced react-native-tizen behind
a .NET app, webOS needs no shell, so the host itself parses the launch
parameters, registers with the app manager and talks to the TV's services.

Consequence: who may publish a native app in LG's store is LG's decision, and
its public pages name web apps only; LG's own Flutter tool produces native
packages for webOS 26. Until LG says otherwise, a package runs on a TV in
Developer Mode and is distributed as homebrew is
([webos-tv-platform.md](reference/webos-tv-platform.md), section 1). No
document here may promise LG Content Store.

## Skia draws, SDL opens the window

webOS has no UI toolkit a native app may link: it gives an app a Wayland
surface and OpenGL ES. The host draws every view with Skia (Ganesh on OpenGL
ES 2 or 3, milestone m157, built from pinned sources by Skia's own GN build)
and lays out text with SkParagraph, so the engine that measures a paragraph is
the one that draws it. The window, the OpenGL context, remote keys, the
pointer and the on-screen keyboard come from SDL 3, webosbrew's fork, linked
statically: the TV's own SDL is a different library on each webOS release, and
webOS moves its Wayland protocol requests between releases, which the fork
already handles ([webos-window-input.md](reference/webos-window-input.md),
sections 4 to 6; [skia-rendering.md](reference/skia-rendering.md)).

Consequence: Skia is built once per machine and target, outside any one
runtime build (`RN_WEBOS_SKIA_ROOT`), because it takes minutes and does not
depend on the app. The simulator runs the same Skia and the same SDL source,
on X11 and Mesa. Skia's API moves between milestones: a name is looked up in
the pinned source, never remembered.

## One scene, redrawn when it changes

A mounted view is plain state: its box, its transform, what it shows. Nothing
is drawn until a view changes; the next display frame then walks the views and
draws the whole scene, back to front, culling what the clip rejects
(`render/Scene`, `views/ComponentView`). A view's opacity goes into its paint
when it draws one thing, and into a layer only when it draws several. There is
no retained object graph to keep in step, which is what most of
react-native-tizen's view code does for Evas.

Consequence: a frame's cost is the visible views, so a view must not allocate,
decode or lay out while drawing: images decode off the main thread, a
paragraph is laid out once and kept. Repainting only what changed waits for a
measurement on a TV ([skia-rendering.md](reference/skia-rendering.md),
section 7).

## The host owns the main loop

One loop on the main thread waits on SDL's events, runs tasks posted from
other threads, timers, and one tick per display frame while something asks for
frames (`platform/MainLoop`). The main thread alone touches the window, the
scene and the views. JavaScript runs on its own thread; Fabric lays out there
and measures text there, under the text engine's lock.

On a computer that tick slows down when it is not needed (`platform/FramePace`):
two seconds after the last key, movement or press it comes about 60 times a
second on a faster display, and once a second while the window is out of sight.
A film that plays keeps every frame of the display.

Consequence: an animation that never ends costs little while nobody watches, and
code that counts frames counts slower: measure time with the frame's own.

## LLVM, a static GCC runtime, one sysroot older than any TV

The runtime is compiled with clang and linked with lld against openlgtv's SDK:
a glibc 2.12.2 sysroot, older than the oldest TV's 2.14.1, with GCC 16.2's
libstdc++, libgcc and libatomic linked statically. One 32-bit armv7 executable
(softfp, NEON, Thumb-2) then runs on every release; no webOS release gives an
app a 64-bit userland. What the sources call beyond glibc 2.12.2 is defined,
hidden, in `runtime/compat/`. From the TV the executable links only libraries
every release has under the same name, and the build fails on any other
(`runtime/cmake/WebOSPlatform.cmake`); everything else is compiled in or opened
with `dlopen`. It is linked at a fixed address, as the SDK's own executables
are: the SDK's `libatomic.a` is not position independent. The SDK is built for
a Linux host and serves macOS too, since clang reads only its target files
([webos-native-toolchain.md](reference/webos-native-toolchain.md)).

Consequence: no TV was at hand for the port, so `scripts/check-tv-binary.ts`
checks every executable against webosbrew's firmware symbol data, 14 images
from webOS 1.2 to 11.2, and that is the evidence until a TV runs one.

## webOS 4 is the floor

One executable runs on webOS TV 4.x (2018) and every later release. Every
image back to 1.2 has what the executable imports, and SDL finds every Wayland
function it requires from 3.4 on; 4 is the floor because the jailer mis-sets an
app's directory permissions before it and native apps are only properly
supported from it ([webos-native-toolchain.md](reference/webos-native-toolchain.md),
sections 4 and 9). A feature that needs a newer webOS checks the TV's version
at run time and says why it is off.

## libcurl and Mbed TLS inside the runtime

A TV's libcurl changes SONAME at webOS 5 and lacks calls the host makes before
webOS 7; its OpenSSL has four SONAMEs, no TLS 1.3 before webOS 6 and a root
list as old as the firmware. The runtime compiles libcurl with Mbed TLS in,
HTTP and HTTPS only, and every package ships Mozilla's roots as
`res/cacert.pem`, which the host names for every transfer. The simulator links
the same two.

Consequence: a TLS fix reaches users with a release of this package, not with
the TV's firmware.

## ICU inside the runtime, FormatJS for the rest of `Intl`

As in react-native-tizen: the runtime compiles ICU from source, statically,
symbols hidden, and each package ships an `icudt<version>l.dat` trimmed to the
app's locales; Hermes' Intl and Unicode functions run on it, and every bundle
carries FormatJS's `PluralRules`, `NumberFormat` and `RelativeTimeFormat` over
Hermes' gaps ([intl.md](reference/intl.md)). On webOS the same ICU also breaks
text into lines for Skia, so the data keeps ICU's break rules and the
dictionaries of the app's scripts.

## `Platform.OS === 'webos'`, with Android's sources underneath

A bundle for the `webos` platform resolves every module as Android would,
React Native's Android sources being the closest to a TV, then takes a
`.webos.*` file beside the one found. Metro is never asked for the `webos`
platform itself, since Expo's resolver throws for a platform it does not know.
Apps can tell webOS apart, as they can Windows or macOS. The price is the code
that compares `Platform.OS` with `'android'` or `'ios'`: `'webos'` matches
neither. Where the Android branch matters, this package overrides the file
(`react-native-overrides/`); `Platform.select` reads `webos`, then `android`,
then `native`, then `default`.

## Remote presses arrive as tvOS reports them

`useTVEventHandler` receives one event per press with `eventKeyAction: 1`, at
its release, and a key held 300 ms sends `long<Key>` with `0` when the hold
starts and `1` when it ends. Only the keys tvOS reports holds for hold that
way. The TV's repeats of a held key never reach the app. While a `<TextInput>`
has the keyboard, keys go to it first. Back goes to `BackHandler`
(`hardwareBackPress`) once, at its release, or to the last `Modal` mounted as
`onRequestClose`.

Consequence: Back reaches an app only because its surface claims it; Exit and
Home are never claimed, so the TV can always close the app. Keys are matched
on SDL's scancodes, and on the Linux key code where SDL has none
([webos-window-input.md](reference/webos-window-input.md), section 15).

## The pointer is a mouse

LG's remote has a pointer, and an app that ignores it feels broken on an LG
TV. It reaches the app as a mouse: moving it sends W3C pointer enter and leave
events, which `Pressable` reports as `onHoverIn` and `onHoverOut`; its button
sends touches, which React Native's responder system turns into presses; its
wheel scrolls the nearest scroll view, along one axis at a time, gliding over
each notch. On a computer the content follows the fingers on a trackpad, and
Shift turns a wheel sideways on Windows and Linux, as in a browser.
react-native-tizen has no counterpart.

Consequence: there is still no native focus engine: `focusable`,
`hasTVPreferredFocus` and `TVFocusGuideView` do nothing, and an app keeps its
focused item in state. An app that wants the pointer to move that focus does
it in `onHoverIn`.

## Fatal JavaScript errors

A development build shows a native red error screen with the stack, even
before React rendered anything, and Back closes the app. A release build logs
the error and exits.

## A development runtime and a release runtime

The executable comes in two flavours. A development build carries
`runtime/host/devsupport/`, which talks to a dev server when the runtime
config has a `bundleUrl`, and Hermes built with its debugger. A release build
is compiled without any of it. CMake's `RN_WEBOS_DEVELOPMENT` picks the
flavour, and each has its own build directory.

## Logs travel over the network

A retail TV shows a developer no log of a native app. A development build
streams every log line, and native crash reports, to `rn-webos` over TCP.

## One logical 1920x1080 screen

Apps lay out for 1920x1080, whatever surface the TV gives the app, and the
host scales to it. A UHD TV gives an app a 1920x1080 surface; a Full HD model
gives 1280x720, where the point scale is 2/3.

## Expo on webOS

`globalThis.expo` is installed from expo-modules-core's own C++, and Expo
modules for webOS are written in C++ and registered with
`RN_WEBOS_EXPO_MODULE`. The global `fetch` is `expo/fetch`, served by the
host's `ExpoFetchModule`; React Native's own `fetch` works too.

## Everything registers itself

TurboModules (`RN_WEBOS_PLATFORM_MODULE`), native views
(`RN_WEBOS_COMPONENT_VIEW`), Fabric component descriptors
(`RN_WEBOS_COMPONENT_DESCRIPTOR`) and Expo modules (`RN_WEBOS_EXPO_MODULE`) add
themselves from their own file. A feature is new files, not an edit to a
central list.

## Native libraries come from codegen

A package with a `codegenConfig` is compiled into the runtime: its codegen C++
output, plus a webOS implementation the package declares (`"webos": { "cmake":
... }` in its package.json) or, failing that, one this package bundles under
`runtime/host/src/<dir>` with a `library.json`. See
[native-modules.md](native-modules.md).

## The TV's services are Luna calls, made by the host

The app manager, the settings, the media pipeline and the rest of webOS answer
JSON calls on the Luna bus. The host reaches it through LG's `libhelpers.so.2`,
which every release has, opened at run time (`platform/LunaBus`), so nothing
links a library whose C++ interface changes between releases. Samsung's voice
service and Smart Hub preview, which react-native-tizen wraps, have no
counterpart here.

Consequence: in the simulator the bus is absent, and whatever depends on it
answers as on a TV that refuses the call.

## The CLI reaches the TV itself

`rn-webos` talks to a TV in Developer Mode over SSH, with the key the TV's own
key server hands out, and runs the Luna commands an install, a launch and a
removal take; it presses remote keys over the TV's second-screen protocol. LG's
`ares-*` commands are never run
([webos-device-protocol.md](reference/webos-device-protocol.md),
[webos-remote-control.md](reference/webos-remote-control.md)).

## The simulator is a program of the computer

A virtual machine or a display server between the app and the computer costs
minutes on the first start and gigabytes of disk, and ties the simulator to one
system. The host needs neither. It draws through EGL, which gives an OpenGL ES
context with no display on Mesa and on ANGLE; SDL's `dummy` driver delivers its
events; and the CLI drives it through a FIFO, a named pipe on Windows. So the
simulator is the runtime compiled for macOS, Linux or Windows, started as any
program, and a window is a view of its screen that opens and closes while the
app runs.

The runtime of a Windows computer is compiled on Linux, by llvm-mingw. Its
sources are the ones of a TV, written for clang and POSIX, and Microsoft's
compiler and SDK take neither. llvm-mingw is clang with headers that are free to
download on a CI runner.

Consequence: what only a compositor does (another app over this one, the TV's
own keyboard) is a command on the FIFO, and a TV checks the rest.

## Packages are written in TypeScript, and not signed

`rn-webos` writes the `.ipk` itself: an `ar` archive of a control file and a
data tree, as LG's CLI lays it out
([webos-ipk-format.md](reference/webos-ipk-format.md)). A webOS package carries
no signature, so the certificates, profiles and passwords of react-native-tizen
have no counterpart.

## Everything webOS has a Node API

What `rn-webos` does to a TV is exported from
`@kromatv/react-native-webos/webos`, and the CLI commands are thin layers over
the same functions. That entry point is public API under semver.

## Expo sees a config plugin and a dev tools plugin

The webOS settings are the props of this package's config plugin
(`app.plugin.js`), and the package is also a dev tools plugin
(`expo-module.config.json`): `npx expo start` lists Run on TV, Run in
simulator and Find TVs. Expo has no `run:webos`, so `rn-webos` keeps its own
commands. A config plugin cannot add a platform to Metro, so a wrapper around
the app's Metro config does; `npx rn-webos init` writes it.

## One Metro wrapper for every TV platform

An app on several TVs would chain one wrapper per platform,
`withWebOS(withTizen(config))`, and edit its Metro config for each platform it
adds. `withTV` is the one call instead. It takes `withWebOS` and the wrapper of
every other TV platform among the app's dependencies: a package is one when
its `package.json` has `reactNativeTvPlatform.metro`, a subpath of its own
`exports` whose module exports the wrapper as `withTvPlatform`. This package
declares itself the same way, so `withTV` from `@kromatv/react-native-tizen`
finds it. The other wrappers are loaded with `require`, which takes an ES
module from Node 22.12 on, below this package's floor.

No package names another: the declaration is the whole contract, and a third
platform joins by shipping it. The wrappers run in the order of the package
names, so the config does not depend on which package `withTV` came from.
`withWebOS` stays, for an app that wants `webos` alone or an order of its own.

## A TV platform says what it is, and steps aside for a package that groups them

Beside its Metro entry, `reactNativeTvPlatform` names the `platform`, `webos`,
and the `cli`, `rn-webos`: enough for a package that knows no platform to offer
`run:webos`, by starting this package's own `run` with the arguments it was
given. The options, the help and the exit code stay this package's.

Inside `expo start`, two platform packages would each add a `t`. So the keys
have one owner. Each platform package registers a provider under its platform
in a registry on `globalThis`, `Symbol.for('reactNativeTvPlatform.start')`: its
targets, and a function that opens the app on one of them or on the TV used
last. A package that offers one key for every platform sets `claimed` there,
and this package then adds no key and prints no usage line. It decides when
Expo starts reading keys, by which time every dev tools plugin has loaded
([expo-cli-integration.md](reference/expo-cli-integration.md), section 7), so
the order the plugins load in does not matter. With nothing claimed, `t` and
shift+t are this package's, as before.

## A Linux computer runs the LG runtime, and is a platform of its own

A Steam Deck, a Steam Machine or a small computer under a television runs the
runtime this package already builds for Linux as a simulator: the same host,
Skia, SDL, Hermes and Fabric, compiled with `RN_WEBOS_COMPUTER` as a release, with
a real window, controllers, sleep and the desktop's names added. Its
`Platform.OS` is `'linux'`, so an app can tell it from a TV, and resolves
Android's sources underneath as `webos` does.

It lives in this package, under `src/linux/` and `runtime/linux/`, with a bin
of its own, `rn-linux`: a fourth package would hold a copy of the runtime or
import this one, and no package here imports another. `reactNativeTvPlatform`
names it under `also`, which an earlier `@kromatv/react-native-tv` ignores.
`withTV` of this package alone still adds `webos` only; `withLinux` adds
`linux`.

An app for a Linux computer is one AppImage. A Flatpak would put the app on
Flathub or ask every owner to add a repository, and its sandbox hides the
controller and libei's socket; a system package cannot be installed on SteamOS,
whose `/usr` is read only. The AppImage installs, updates and removes itself
with the shell scripts of `runtime/linux/app/`, which are tested as scripts, and
asks Steam to add it to the library rather than writing Steam's own file
([steam-deck.md](reference/steam-deck.md), section 3).

Video is played by an mpv library built from pinned sources with the app
(`runtime/mpv/`), LGPL parts only, because SteamOS's FFmpeg changes with
the system and its mpv is not installed. The driver, libva and the sound server
stay the computer's.

Consequence: `rn-linux package` runs on x86-64 Linux only, and the C library of
the computer that builds is the oldest the app runs on. An update is a whole
new file, checked against the digest of its feed, which comes over https from
the address the app was built with.

## Windows runs it too, in a window

An app for Windows is the runtime of the simulator for Windows, a release of it
compiled with `RN_WEBOS_COMPUTER`: SDL's window, ANGLE over Direct3D 11, and the
libmpv of the Linux app, cross-compiled from the same recipe (`runtime/mpv/`).
react-native-windows would be a second renderer, on another React Native than
the TVs', with other bugs. `Platform.OS` is `'windows'`, as there, and a
library's `.windows.*` file is passed over, since it asks for the native views of
react-native-windows.

`react-native-webos.json` says whether an app has a window: one with `window`
opens in it, and one without fills the screen, as on a TV and a Steam Deck.

It is built on Linux alone, by llvm-mingw and NSIS, so one CI runner makes every
computer's app but a Mac's. The installer works for one user, in
`%LOCALAPPDATA%\Programs`: no question about an administrator at the first
install, and none at an update.

The app updates itself with that installer, once its owner closes it, because
Windows keeps the files of a program that runs and a restart nobody asked for
stops a film. It takes only an installer signed with the key it was built with:
https says which server answered, not who made the file, and a server that serves
downloads is easier to break into than a key that never leaves its owner. The
signature is minisign's and the feed is Tauri's, two formats with tools of their
own, which also lets an app made with Tauri update into this one. Ed25519 and
BLAKE2b come from Monocypher, since Mbed TLS has neither.

## A Mac runs it too

An app for the Mac is the runtime of the simulator for macOS, a release of it
with `RN_WEBOS_COMPUTER`: SDL's window, ANGLE over Metal, and the libmpv of the
other two, whose recipe gets one file of ours. mpv shows what VideoToolbox
decodes through Apple's own OpenGL, and the runtime draws with ANGLE, so
`runtime/mpv/hwdec_mac_gl.c` binds the same pictures as ANGLE's textures.
Without it each frame of a 4K film would go through the processor's memory.

It is not Mac Catalyst or react-native-macos, for the reasons there is no
react-native-windows: one renderer draws the same on every screen.

It is built on a Mac, unlike the other two: Apple's SDK is licensed for its own
computers, and `codesign` and `hdiutil` are there. It serves Apple silicon only.

The update is a `.tar.gz` of the app, which takes the place of the old one in one
step, so there is no installer to write, and none to run.

What a computer's apps share is in `src/computer/`: the settings, the runtime's
build, the player and the icon. `src/linux/`, `src/windows/` and `src/macos/`
hold what one system packs.

## The package ships JavaScript, and the CLI runs on Node

`bun run build` compiles `src/` to `dist/` with `tsc`, one file per source at
the same depth; `exports` and `bin` point at `dist/`, and `prepare` builds it.
The CLI uses Node's APIs only. No source may use a Bun API, and a file that
finds another through `import.meta.url` must keep the same depth under `src/`
and `dist/`.

## What a TV has verified is written down

The port was made without an LG TV: every platform fact comes from
documentation or source, and every behaviour was first checked in the
simulator only. Each reference file lists what a TV must settle, and a claim
becomes "verified on hardware" only with the TV's model, year and webOS version
beside it. [reference/hardware-verification.md](reference/hardware-verification.md)
is the record of what ran on which TV; the first run was on 2026-11-11, in
LG's Cloud Test Lab.
