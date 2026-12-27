# webOS TV simulator

A virtual LG TV on your computer. `rn-webos simulator` builds the same
runtime a TV runs (the host in `runtime/host`, Hermes, Fabric, Expo Modules,
drawn with Skia) as a program of this computer, runs the app on a 1920x1080
screen, and lets you watch it, drive it with a remote and its pointer, read its
logs and debug its crashes. It runs headless, for scripts, agents and CI, or
in a window.

It runs on macOS, Linux and Windows, on Apple silicon, aarch64 and x86-64, with
no virtual machine, no emulator and no display server. LG's own webOS TV
Simulator runs web apps only.

## Quick start

```sh
cd my-app
rn-webos simulator run          # headless: build, bundle, start, print the logs
rn-webos simulator run --gui    # the same, and show the screen in a window
```

The first `run` names what the computer lacks to compile the runtime, with the
command that installs it. Then it compiles Skia and React Native, once, in
minutes. After that, `run` rebuilds only what changed and takes seconds. An app
that [publishes its runtimes](#runtimes-built-elsewhere) compiles nothing.
Ctrl+C stops printing logs; the app keeps running for the commands below.

## Headless or in a window

The app always draws into a screen of its own, which no display shows. Headless
is the default: `screenshot`, `key` and `logs` work on it with nothing else
running, on a computer with no display and over SSH.

`rn-webos simulator view` (or `run --gui`) shows that screen in a window. While
it has the focus, the keyboard is the remote: the arrows, Enter, Esc (Back), F1
to F4 for the colour keys, F5 for Info, F6 for Guide and F7 for Play/Pause. The
mouse is the remote's pointer, and its wheel the remote's. The window takes any
size, and the app still draws at the TV's. Closing it leaves the app running,
and the other commands work while it is open.

## Commands

Run them in the app's directory, or pass `--project <dir>`. `--verbose` shows
everything the tools inside print. Every action takes `--instance <name>` (see
[Several instances](#several-instances)); without it, the instance is
`$RN_WEBOS_SIMULATOR_INSTANCE`, else `default`.

| Command | What it does |
| --- | --- |
| `run` | Builds the runtime, bundles the app with Metro and Hermes, starts it and prints its logs. `--bundle <file.hbc>` starts a ready bundle instead, with the `assets` folder beside it; `--no-logs` returns once the app shows its first screen; `--level` works as for `rn-webos run`; `--tv <year>` behaves as [a TV of that year](#as-a-tv-of-a-model-year). The logs come in on the instance's own port; `--log-port` picks another. |
| `view` | Shows the screen of the running app in a window. |
| `screenshot [--out <file.png>]` | Saves the screen as a PNG and prints the path. Default `~/.cache/react-native-webos/simulator/<instance>/screenshot.png`. |
| `key <key>...` | Presses remote keys in order: `key Down Down Enter`. `<key>:<milliseconds>` holds one: `key Enter:800`. |
| `text <text>` | Types into the focused text field, as the TV's on-screen keyboard commits text. |
| `pointer <x> <y>`, `click [<x> <y>]`, `wheel <notches>` | Moves the remote's pointer to a screen pixel, presses its button there, or turns its wheel: `wheel -3` scrolls down three notches. |
| `push <file> <path>` | Copies a file into the app's data, where `expo-file-system` finds it at `Paths.document`: a session to start signed in, a database to start from. The app need not run; one that read the file already reads it again after `restart`. |
| `pause`, `resume` | Sends the app to the background and back: `AppState` changes as on a TV. |
| `open-url <url>` | Delivers a deep link, as the TV does when another app opens this one. |
| `relaunch [--params <json>]` | Launches the running app again with new parameters, as the TV's app manager does: `relaunch --params '{"contentTarget":"myapp://item/42"}'`. `run` and `restart` take `--params` too, for the first launch. |
| `restart` | Starts the staged app again, without rebuilding. `--screen 1280x720` starts it on the screen a Full HD TV gives an app, and `--screen 1920x1080` puts a UHD TV's back; `--tv <year>` starts it as [a TV of that year](#as-a-tv-of-a-model-year); `run` takes both too. |
| `build` | Rebuilds the app's native runtime only, after a change in `runtime/`; `restart` then runs it. Apps with the same native libraries share it (see [Runtime builds](#runtime-builds)). |
| `logs [-f] [-n <lines>]` | Prints the app's stdout and stderr, and follows them with `-f`. |
| `crash` | Prints the backtrace of the instance's last native crash, with the function of each frame. |
| `perf [--duration <s>] [--out <file>]` | Prints the app's frame times, thread load and heap every second, then a summary, as [`rn-webos perf`](cli.md#rn-webos-perf) does, on the instance's log port. It needs the port, so stop a `run` that prints its logs, or start it with `--no-logs`. |
| `status` | Shows the runtime builds, then every instance: its app, its runtime and its log port. |
| `pack [--out <dir>]` | Compiles that runtime and writes it as an archive for [other computers](#runtimes-built-elsewhere), unless it is published already. |
| `clean` | Deletes every runtime build no instance runs. |
| `stop` | Stops the instance's app. Every other instance keeps running. |

### As a TV of a model year

A computer runs the app many times faster than a TV, so a screen that is smooth
here can stutter there. `run --tv 2021` and `restart --tv 2021` start the app as
an LG TV of that model year, from 2018 to 2026:

| | With `--tv <year>` | Without |
| --- | --- | --- |
| Speed | a TV's: the main loop and the JavaScript thread wait after each stretch of work as long as a TV would have gone on with it | this computer's |
| `Platform.Version` | the platform version the year's sets came with, 6 for 2021 | 10 |
| Codecs the player refuses | TrueHD, FLAC and 10-bit H.264, plus Opus before 2024 and AV1 before 2020 | TrueHD, FLAC and 10-bit H.264 |

The panel is Ultra HD on a 1920x1080 screen and Full HD on a 1280x720 one, as
on a TV. The speed is [an estimate](benchmarks.md#the-simulator-at-a-tvs-speed),
the same for every year. The runtime times a short loop when it starts, so a
faster or slower computer lands on the same speed, as long as it has a processor
to spare for each of the two threads.

### Remote keys

`key` hands the app the key event the TV's remote sends, through the app's
control channel, so a key takes the same path as on a TV and can be held for an
exact time (see `runtime/host/src/input`):

| Key | What the app receives |
| --- | --- |
| `Left` `Right` `Up` `Down` | the arrow keys |
| `Enter` (or `Ok`, `Select`) | Return |
| `Back` | the remote's Back key |
| `Play` `Pause` `PlayPause` `Stop` `Record` | the media keys |
| `Rewind` `FastForward` `Previous` `Next` | the transport keys |
| `ChannelUp` `ChannelDown` `Guide` `Info` | the same |
| `Red` `Green` `Yellow` `Blue` | the colour keys |
| `0` to `9`, `Backspace`, `Escape`, `Tab` | the same |

The app logs a name it does not know and ignores it. Exit and Home never reach
an app on a TV, so the simulator has neither: `stop` ends the app. When Back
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
export RN_WEBOS_SIMULATOR_INSTANCE=checkout-focus
rn-webos simulator run --no-logs
rn-webos simulator key Down Enter
rn-webos simulator screenshot --out /tmp/checkout-focus.png

rn-webos simulator run --no-logs --instance settings-page   # the same, beside it
```

A name is 1 to 32 lowercase letters, digits, `-` or `_`. Its log port comes from
the name alone: 44000 for `default`, and 44001 + FNV-1a(name) mod 999 for any
other. The Samsung simulator, `rn-tizen`, uses other ports, so both run beside
each other. Two names can land on the same port; the second to start then fails
and needs another name, or `--log-port`.

What instances share is the runtime build of each set of native libraries.

## Runtime builds

The runtime compiles the app's native libraries in (`react-native-svg`, an
Expo module, the app's own modules), so the simulator keeps one build per set of
them, under `~/rn-webos-simulator/build/runtimes/<key>`. The key is the first
12 hex digits of a SHA-256 over this package's `runtime/` (real path), the
app's react-native, expo-modules-core and expo-modules-jsi (name, version,
real path) and each native library (name,
version, real path, the webOS implementation compiled for it). Two apps with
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
["@kromatv/react-native-webos", {
  "package": "com.example.myapp",
  "simulatorRuntimes": "https://github.com/example/myapp/releases/download/simulator-runtimes"
}]
```

`pack --out <dir>`, on a CI runner, compiles the app's runtime there and writes
`react-native-webos-simulator-<macos|linux|windows>-<arch>-<fingerprint>.tar.gz`,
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
- The archive holds the executable with its symbols and no debug information:
  `crash` names functions, without files and lines.
- A runtime compiled on Linux runs on the Ubuntu release it was compiled on, or a
  later one; one compiled on a Mac runs on macOS 14 or later; one compiled for
  Windows runs on Windows 10 version 1809 or later.

## Debugging

- **Logs.** `run` prints the app's logs as `rn-webos run` does for a TV, from
  the same log stream. `logs` prints everything the app wrote to stdout and
  stderr, including native lines the stream does not carry.
- **Native crashes.** The runtime writes a report to its log when it crashes, as
  on a TV. `crash` prints the instance's last one with the function of each
  frame, down to the file and line in `runtime/host` for a runtime compiled
  here. It names them with `llvm-symbolizer`, or `atos` on a Mac. On Windows it
  names functions where LLVM is installed, and prints addresses elsewhere.
  `status` says which app crashed.
- **A Full HD TV.** A Full HD model gives an app a 1280x720 screen, on which
  the logical 1920x1080 screen draws at 2/3. `run --screen 1280x720` and
  `restart --screen 1280x720` start the app on one; the instance keeps the size
  until `--screen 1920x1080` puts it back. Screenshots and pointer positions
  are then in that screen's pixels.
- **A debugger.** The runtime is built `RelWithDebInfo`; Skia is built optimized,
  without debug information. `lldb -p` or `gdb -p` with the process id `status`
  prints attaches to the running app.

A loop that works for a developer and for an agent:

```sh
rn-webos simulator run --no-logs
rn-webos simulator key Down Enter
rn-webos simulator screenshot --out /tmp/screen.png   # then look at it
rn-webos simulator logs -n 50
# edit runtime/host, then:
rn-webos simulator build && rn-webos simulator restart
```

## How it works

| Piece | What it does |
| --- | --- |
| [`../runtime/cmake/Simulator.cmake`](../runtime/cmake/Simulator.cmake) | With `-DRN_WEBOS_SIMULATOR=ON`, the runtime builds for this computer. The OpenGL ES a TV's sysroot provides comes from Mesa on Linux and from ANGLE elsewhere, where it draws with Metal on a Mac and Direct3D 11 on Windows ([`Angle.cmake`](../runtime/cmake/Angle.cmake)). `runtime/host` builds unchanged. |
| [`../runtime/windows/`](../runtime/windows) | What the runtime and an app's own native code call that Windows does not have, such as `mmap`, `poll` and sockets closed with `close`, over what it has. A file of `runtime/host` that differs there has a twin whose name ends in `Windows`. |
| [`SimulatorScreen`](../runtime/host/src/platform/SimulatorScreen.h) | The screen: an OpenGL ES context that needs no display. When `view` asks, it opens a window with SDL and shows each frame there. |
| [`SimulatorControl`](../runtime/host/src/platform/SimulatorControl.h) | What drives the app: a FIFO in the instance's directory, a named pipe on Windows, from which it reads `pause`, `open-url`, `screenshot`, remote keys, pointer moves and the rest, one per line. |
| The app itself | The same `react-native-webos` executable as on a TV. It takes its directories from the environment (`RN_WEBOS_RESOURCE_DIR`, `RN_WEBOS_APP_DATA_DIR`). The TV's Luna bus does not exist here, so what depends on it answers as on a TV that refuses the call. |
| [`../src/simulator/`](../src/simulator) | The CLI side: it compiles or downloads the runtime, stages the bundle as a TV package's `res` directory, starts the app and writes to its FIFO. |

Everything is under `~/rn-webos-simulator`, or the directory
`RN_WEBOS_SIMULATOR_HOME` names: the builds in `build`, behind ccache, and each
instance's files in `instances/<instance>`, with the key of the build it runs in
`runtime`.

## Prerequisites and footprint

- To run a published runtime: macOS 14 or later, Linux with Mesa and libmpv, or
  Windows 10 version 1809 or later. On Debian and Ubuntu 24.04 or later, `run`
  names the packages it lacks.
- To compile one: Xcode's command line tools, CMake and Ninja on a Mac; clang,
  CMake, Ninja and the packages `run` names on Linux.
- About 4 GB of disk to compile, and about 2 GB more per set of native
  libraries, four at most unless instances hold more. `rn-webos simulator clean`
  frees the builds no instance runs; removing `~/rn-webos-simulator` frees all
  of it.
- For films on Windows: `libmpv-2.dll`, in a directory of the `PATH`.

## Limits

- **Close to a TV, not identical.** Skia, SkParagraph and the views are the
  same code, so layout and drawing match; the fonts (this computer's here, LG's
  on a TV) and the OpenGL ES driver (Mesa or ANGLE here, the TV's there) differ,
  so font metrics and timings do.
- **No webOS services.** There is no Luna bus: no app manager, no settings
  service, no media pipeline.
- **Video is decoded by libmpv,** under the app's pixels as on a TV, with the
  position, buffering and errors the TV's pipeline reports. It refuses the codecs
  LG lists for no TV of the year ([As a TV of a model year](#as-a-tv-of-a-model-year)),
  and otherwise decodes what FFmpeg decodes, so a file that plays here can still
  fail on a set: a container, a profile or a resolution its decoder does not
  take. Without libmpv, or with `RN_WEBOS_SIMULATOR_VIDEO=clock`, a test picture shows the
  player's state instead and no source is opened.
- **A TV's speed is an average.** `--tv` slows the two threads the app's code
  runs on. A TV's GPU, video decoder, memory and storage are not simulated.
- **No on-screen keyboard.** Text reaches a field through the control channel.
- **64-bit, not armv7l.** 64-bit pointers and other atomics: a bug that only
  shows on a 32-bit TV does not reproduce here. The runtime links this
  computer's own C and C++ libraries, where a TV build carries its own
  libstdc++.
