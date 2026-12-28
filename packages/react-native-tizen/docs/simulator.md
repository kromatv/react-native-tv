# Tizen TV simulator

A virtual Samsung TV on your computer. `rn-tizen simulator` builds the same
runtime a TV runs (the host in `runtime/host`, Hermes, Fabric, Expo Modules,
drawn with EFL and Evas) as a program of this computer, runs the app on a
1920x1080 screen, and lets you watch it, drive it with a remote, read its logs
and debug its crashes. It runs headless, for scripts, agents and CI, or in a
window.

It runs on macOS, Linux and Windows, on Apple silicon, aarch64 and x86-64, with
no virtual machine, no emulator and no display server. Samsung's TV emulator is
x86-64 only and runs a whole TV image.

## Quick start

```sh
cd my-app
rn-tizen simulator run          # headless: build, bundle, start, print the logs
rn-tizen simulator run --gui    # the same, and show the screen in a window
```

The first `run` names what the computer lacks to compile the runtime, with the
command that installs it. Then it compiles EFL and React Native, once, in
minutes. After that, `run` rebuilds only what changed and takes seconds. An app
that [publishes its runtimes](#runtimes-built-elsewhere) compiles nothing.
Ctrl+C stops printing logs; the app keeps running for the commands below.

## Headless or in a window

The app always draws into a screen of its own, which no display shows. Headless
is the default: `screenshot`, `key` and `logs` work on it with nothing else
running, on a computer with no display and over SSH.

`rn-tizen simulator view` (or `run --gui`) shows that screen in a window. While
it has the focus, the keyboard is the remote: the arrows, Enter, Esc (Back), F1
to F4 for the colour keys, F5 for Info, F6 for Guide and F7 for Play/Pause. The
window takes any size, and the app still draws at the TV's. Closing it leaves
the app running, and the other commands work while it is open.

## Commands

Run them in the app's directory, or pass `--project <dir>`. `--verbose` shows
everything the tools inside print. Every action takes `--instance <name>` (see
[Several instances](#several-instances)); without it, the instance is
`$RN_TIZEN_SIMULATOR_INSTANCE`, else `default`.

| Command | What it does |
| --- | --- |
| `run` | Builds the runtime, bundles the app with Metro and Hermes, starts it and prints its logs. `--bundle <file.hbc>` starts a ready bundle instead, with the `assets` folder beside it; `--no-logs` returns once the app shows its first screen; `--level` works as for `rn-tizen run`; `--tv <year>` behaves as [a TV of that year](#as-a-tv-of-a-model-year). The logs come in on the instance's own port; `--log-port` picks another. |
| `view` | Shows the screen of the running app in a window. |
| `screenshot [--out <file.png>]` | Saves the screen as a PNG and prints the path. Default `~/.cache/react-native-tizen/simulator/<instance>/screenshot.png`. |
| `key <key>...` | Presses remote keys in order: `key Down Down Enter`. `<key>:<milliseconds>` holds one: `key Enter:800`. |
| `text <text>` | Types into the focused text field, as the TV's on-screen keyboard commits text. |
| `push <file> <path>` | Copies a file into the app's data, where `expo-file-system` finds it at `Paths.document`: a session to start signed in, a database to start from. The app need not run; one that read the file already reads it again after `restart`. |
| `pause`, `resume` | Sends the app to the background and back: `AppState` changes as on a TV. |
| `open-url <url>` | Delivers a deep link, as the TV does when another app opens this one. |
| `tile <url>` | Delivers a deep link as a Smart Hub preview tile press does: `SmartHubPreview.launchedFromTile` turns true. The simulator has no Smart Hub, so `SmartHubPreview.set` answers `published: false`. |
| `voice <json>` | Hands the app one voice command as the TV's shell builds it after Samsung's voice service (`'{"type":"selectTitle","title":"Dune"}'`, `'{"type":"skip","seconds":30}'`, `'{"type":"search","utterance":"blade runner"}'`), and logs the app state and content context it would answer. The simulator has no voice service, so `Voice.isAvailable` stays false. |
| `restart` | Starts the staged app again, without rebuilding, with `--tv <year>` as [a TV of that year](#as-a-tv-of-a-model-year). |
| `build` | Rebuilds the app's native runtime only, after a change in `runtime/`; `restart` then runs it. Apps with the same native libraries share it (see [Runtime builds](#runtime-builds)). |
| `logs [-f] [-n <lines>]` | Prints the app's stdout and stderr, and follows them with `-f`. |
| `crash` | Prints the backtrace of the instance's last native crash, with the function of each frame. |
| `perf [--duration <s>] [--out <file>]` | Prints the app's frame times, thread load and heap every second, then a summary, as [`rn-tizen perf`](cli.md#rn-tizen-perf) does, on the instance's log port. It needs the port, so stop a `run` that prints its logs, or start it with `--no-logs`. |
| `status` | Shows the runtime builds, then every instance: its app, its runtime and its log port. |
| `pack [--out <dir>]` | Compiles that runtime and writes it as an archive for [other computers](#runtimes-built-elsewhere), unless it is published already. |
| `clean` | Deletes every runtime build no instance runs. |
| `stop` | Stops the instance's app. Every other instance keeps running. |

### As a TV of a model year

A computer runs the app many times faster than a TV, so a screen that is smooth
here can stutter there. `run --tv 2024` and `restart --tv 2024` start the app as
a Samsung UHD TV of that model year, from 2018 to 2026:

| | With `--tv <year>` | Without |
| --- | --- | --- |
| Speed | a TV's: the main loop and the JavaScript thread wait after each stretch of work as long as a TV would have gone on with it | this computer's |
| Frame rate | 50 Hz | 60 Hz |
| `Platform.Version` | the Tizen version the year's sets came with | 9.0 |
| Codecs the player refuses | DTS, TrueHD, FLAC and 10-bit H.264, plus AV1 before 2020 | the same, AV1 plays |

The speed is the one of [the set in the benchmarks](benchmarks.md#the-simulator-at-a-tvs-speed),
whatever the year: no other year was measured. The launcher times a short loop
when it starts, so a faster or slower computer lands on the same speed, as long
as it has a processor to spare for each of the two threads.

### Remote keys

`key` hands the app the key event a Samsung remote produces, through the app's
control channel, so a key takes the same path as on a TV and can be held for an
exact time (see `runtime/host/src/input`):

| Key | What the app receives |
| --- | --- |
| `Left` `Right` `Up` `Down` | the same |
| `Enter` (or `Ok`, `Select`) | `Return` |
| `Back`, `Exit`, `Info` | `XF86Back`, `XF86Exit`, `XF86Info` |
| `Play` `Pause` `PlayPause` `Stop` | `XF86AudioPlay` `XF86AudioPause` `XF86AudioPlayPause` `XF86AudioStop` |
| `Rewind` `FastForward` | `XF86AudioRewind` `XF86AudioNext` |
| `Previous` `Next` | `XF86PreviousChapter` `XF86NextChapter` |
| `Red` `Green` `Yellow` `Blue` | `XF86Red` `XF86Green` `XF86Yellow` `XF86Blue` |

`FastForward` sends `XF86AudioNext`, as a Samsung remote's fast forward does.
Any other name goes through as it is, so `key Escape` presses Escape. When Back
leaves the app at its root screen, as on a TV, `restart` starts it again.

## Several instances

The simulator runs any number of apps side by side, one per **instance**, so
several people or agents test at once without pressing keys on each other's app.
Each instance has its own screen, its own app process and staged bundle, its own
data and its own log port. `run` and `restart`
start one instance's app and leave every other running; `stop` stops one
instance; a crash takes down its own instance only, and `crash` reads that
instance's.

Name the instance once per shell, or on each command:

```sh
export RN_TIZEN_SIMULATOR_INSTANCE=checkout-focus
rn-tizen simulator run --no-logs
rn-tizen simulator key Down Enter
rn-tizen simulator screenshot --out /tmp/checkout-focus.png

rn-tizen simulator run --no-logs --instance settings-page   # the same, beside it
```

A name is 1 to 32 lowercase letters, digits, `-` or `_`. Its log port comes from
the name alone: 41000 for `default`, and 41001 + FNV-1a(name) mod 999 for any
other. The LG simulator, `rn-webos`, uses other ports, so both run beside
each other. Two names can land on the same port; the second to start then fails
and needs another name, or `--log-port`.

What instances share is the runtime build of each set of native libraries.

## Runtime builds

The runtime compiles the app's native libraries in (`react-native-svg`, an
Expo module, the app's own modules), so the simulator keeps one build per set of
them, under `~/rn-tizen-simulator/build/runtimes/<key>`. The key is the first
12 hex digits of a SHA-256 over this package's `runtime/` (real path), the
app's react-native, expo-modules-core and expo-modules-jsi (name, version,
real path) and each native library (name,
version, real path, the Tizen implementation compiled for it). Two apps with
the same libraries share a build; an app with one more library gets its own and
keeps it warm, so running one app after the other rebuilds neither.

- `run` builds the app's runtime, then stages the app on it: the instance runs
  that build until it is staged again, and `restart` restarts it there. A build
  never moves another instance to other native code.
- One build of a directory runs at a time; another `run` or `build` of the same
  libraries prints that it is waiting and goes on when the first is done.
  Builds of other libraries run alongside. A build replaces the runtime
  under every instance staged on it, which each picks up at its next `run` or
  `restart`; an app already running keeps the library it loaded.
- Every build compiles through one ccache, hashed relative to its own
  directory (`CCACHE_BASEDIR`, `CCACHE_NOHASHDIR`), so a new set of libraries
  compiles only what the cache has not seen.
- `status` names the build each instance runs.
- After a build, the simulator keeps the 4 most recently used builds
  and deletes older ones, least recently used first, unless an instance is staged
  on one, one is building, or one was used in the last 30 minutes. `clean` deletes every
  build no instance is staged on and none is building, now. A build is about
  2 GB.

### Runtimes built elsewhere

Compiling takes minutes; a runtime another computer compiled is a 10 MB
download. An app says where its runtimes are published in the config plugin:

```json
["@kromatv/react-native-tizen", {
  "package": "com.example.myapp",
  "simulatorRuntimes": "https://github.com/example/myapp/releases/download/simulator-runtimes"
}]
```

`pack --out <dir>`, on a CI runner, compiles the app's runtime there and writes
`react-native-tizen-simulator-<macos|linux|windows>-<arch>-<fingerprint>.tar.gz`,
to upload to that place; it compiles nothing when the file is there already.
`run` then downloads it, and that computer needs none of the compilers.
`run --runtime <archive>` takes one from a file instead, for a computer with no
network or an app that publishes none.

`pack --for windows-x64` or `--for windows-arm64` compiles the runtime of a
Windows computer, on x86-64 Linux or in WSL, with a compiler it downloads.
Windows itself compiles none, so `run` there needs one published, or `--runtime`.

- The fingerprint covers the content of every native source and codegen spec
  the runtime compiles, this package's, React Native's, Expo's and each native
  library's, and the processor. A change to any of them gives another file
  name, so `run` never starts an app on another runtime than its own.
- `run` compiles when nothing is published for the fingerprint, and goes on
  building an app this computer has built. `build` always compiles.
- The archive holds the launcher, the runtime and EFL, with their symbols and no
  debug information: `crash` names functions, without files and lines.
- A runtime compiled on Linux runs on the Ubuntu release it was compiled on, or a
  later one; one compiled on a Mac runs on macOS 14 or later; one compiled for
  Windows runs on Windows 10 version 1809 or later.

## Debugging

- **Logs.** `run` prints the app's logs as `rn-tizen run` does for a TV, from
  the same log stream. `logs` prints everything the app wrote to stdout and
  stderr, including native lines the stream does not carry.
- **Native crashes.** The runtime writes a report to its log when it crashes, as
  on a TV. `crash` prints the instance's last one with the function of each
  frame, down to the file and line in `runtime/host` for a runtime compiled
  here. It names them with `llvm-symbolizer`, or `atos` on a Mac. On Windows it
  names functions where LLVM is installed, and prints addresses elsewhere.
  `status` says which app crashed.
- **A Full HD TV.** An app started with `RN_TIZEN_SIMULATOR_SCREEN_SIZE=1280x720`
  gets a 1280x720 screen, on which the logical 1920x1080 screen draws at 2/3.
- **A debugger.** The runtime is built `RelWithDebInfo`. `lldb -p` or `gdb -p` with the process id `status`
  prints attaches to the running app.

A loop that works for a developer and for an agent:

```sh
rn-tizen simulator run --no-logs
rn-tizen simulator key Down Enter
rn-tizen simulator screenshot --out /tmp/screen.png   # then look at it
rn-tizen simulator logs -n 50
# edit runtime/host, then:
rn-tizen simulator build && rn-tizen simulator restart
```

## How it works

| Piece | What it does |
| --- | --- |
| [`../runtime/cmake/Simulator.cmake`](../runtime/cmake/Simulator.cmake) | With `-DRN_TIZEN_SIMULATOR=ON`, the runtime builds for this computer: `TizenNativeAPI` and `target_link_tizen_libraries()` come from EFL and libcurl plus the shims, so `runtime/host` builds unchanged. |
| [`../runtime/cmake/Efl.cmake`](../runtime/cmake/Efl.cmake) | Builds EFL, the graphics library a Samsung TV draws an app with, from its source: Evas and the Ecore under it, as one library with their fonts and picture codecs, and without the parts that need a desktop. |
| [`../simulator/shims/`](../simulator/shims) | The Tizen APIs a computer has no equivalent for. The app's window is a picture in memory, which [`simulator_screen.h`](../simulator/shims/include/simulator_screen.h) puts over the video's; `player.h` plays with libmpv; `dlog` writes to stderr; `system_info` answers as a 1920x1080 Tizen 9.0 TV named `Simulator` (or at `RN_TIZEN_SIMULATOR_SCREEN_SIZE`, and with `RN_TIZEN_SIMULATOR_PLATFORM_VERSION`); `app_get_data_path` and `app_get_cache_path` return the instance's own directories, `app_get_resource_path` the staged app; `eext_win_keygrab_set` succeeds, as the window always has the focus. |
| [`../simulator/launcher/`](../simulator/launcher) | Replaces the TV's .NET shell (`../shell`): creates the host once the main loop runs, and reads `pause`, `open-url`, `tile`, `voice`, `screenshot`, remote keys and the rest from a FIFO in the instance's directory, a named pipe on Windows, one per line ([`Control.h`](../simulator/launcher/Control.h)). When `view` asks, it opens a window with SDL and shows the screen there. |
| [`../runtime/windows/`](../runtime/windows) | What the runtime and an app's own native code call that Windows does not have, such as `mmap`, `poll` and sockets closed with `close`, over what it has. A file of `runtime/host` that differs there has a twin whose name ends in `Windows`. |
| [`../src/simulator/`](../src/simulator) | The CLI side: it compiles or downloads the runtime, stages the bundle as a TV package's `res` directory, starts the app and writes its commands. |

Everything is under `~/rn-tizen-simulator`, or the directory
`RN_TIZEN_SIMULATOR_HOME` names: the builds in `build`, behind ccache, and each
instance's files in `instances/<instance>`, with the key of the build it runs in
`runtime`.

## Prerequisites and footprint

- To run a published runtime: macOS 14 or later, Linux, or Windows 10 version
  1809 or later. On Debian and Ubuntu 24.04 or later, `run` names the packages it
  lacks.
- For video: libmpv; on Windows `libmpv-2.dll`, in a directory of the `PATH`.
- To compile one: Xcode's command line tools, CMake and Ninja on a Mac; clang,
  CMake, Ninja and the packages `run` names on Linux.
- About 4 GB of disk to compile, and about 2 GB more per set of native
  libraries, four at most unless instances hold more. `rn-tizen simulator clean`
  frees the builds no instance runs; removing `~/rn-tizen-simulator` frees all
  of it.

## Limits

- **Not pixel identical to a TV.** EFL 1.28 draws in software here, with this
  computer's fonts. A TV runs Samsung's EFL on Wayland with its own fonts and
  GPU, so anti-aliasing, font metrics and colour can differ, and a text bug in
  Samsung's EFL does not reproduce here.
- **No Samsung-only APIs.** Only the shims above exist, and `system_info` knows
  a handful of keys. A host change that links another Tizen library fails the
  configure, naming it, until it has a shim. No AVPlay, no Smart Hub, no voice.
- **Video is decoded by libmpv,** under the app's pixels as on a TV, behind the
  same `player.h` calls a TV answers. It refuses the codecs no Samsung TV has a
  decoder for ([As a TV of a model year](#as-a-tv-of-a-model-year)), and
  otherwise decodes what FFmpeg decodes, so a file that plays here can still fail
  on a set: a container, a profile or a resolution its decoder does not take.
  Without libmpv, `player_create` fails and the player reports an error.
- **A TV's speed is an average.** `--tv` slows the two threads the app's code
  runs on. A TV's GPU, video decoder, memory and storage are not simulated.
- **No on-screen keyboard.** Text reaches a field through the control channel.
- **64-bit, not armv7l.** 64-bit pointers and other atomics: a bug that only
  shows on a 32-bit TV does not reproduce here. The runtime links this
  computer's own C and C++ libraries, where a TV build carries its own
  libstdc++.
