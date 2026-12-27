# Tizen TV simulator

A virtual Samsung TV on your computer. `rn-tizen simulator` builds the same
runtime a TV runs (the host in `runtime/host`, Hermes, Fabric, Expo Modules,
drawn with EFL and Evas) for Linux, runs the app on a 1920x1080 screen, and
lets you watch it, drive it with a remote, read its logs and debug its crashes.
It runs headless, for scripts, agents and CI, or with a live screen in the
browser.

On Linux, x86-64 or aarch64, it runs on the computer itself. macOS lacks what
the runtime builds on, so an Apple silicon Mac runs it in an aarch64 Linux VM
under Apple's own hypervisor. Samsung's TV emulator is x86-64 only and runs a
whole TV image.

## Quick start

```sh
brew install lima               # a Mac only
cd my-app
rn-tizen simulator run          # headless: build, bundle, start, print the logs
rn-tizen simulator run --gui    # the same, and open the live screen and remote
```

On Linux, the first `run` names the packages the computer lacks, with the
`apt-get` command that installs them. On a Mac it creates the VM (Ubuntu 26.04,
a few minutes). Then it compiles React Native, once, in about 20 minutes, unless
the app names where its [runtimes are published](#runtimes-built-elsewhere):
it downloads one in seconds. After that, `run` rebuilds only what changed and
takes seconds. Ctrl+C stops printing logs; the app keeps running for the
commands below.

## Headless or with a live screen

The app always draws into a virtual screen. Headless is the default:
`screenshot`, `key` and `logs` work on it with nothing else running.

`rn-tizen simulator view` (or `run --gui`) opens the live screen in the
browser, at `http://127.0.0.1:40000/` for the default instance (`status` prints
every instance's address): the TV picture, updated as it changes,
next to a remote with the D-pad, Back, Exit, media and colour keys. While the
page has the focus, the arrows, Enter, Esc or Backspace (Back) and Space (Play)
work as the remote. The page stays connected across `restart`; after `stop`,
it reconnects once `view` runs again. Headless commands keep working while it
is open.

## Commands

Run them in the app's directory, or pass `--project <dir>`. `--verbose` shows
everything the tools inside print. Every action takes `--instance <name>` (see
[Several instances](#several-instances)); without it, the instance is
`$RN_TIZEN_SIMULATOR_INSTANCE`, else `default`.

| Command | What it does |
| --- | --- |
| `run` | Creates or starts a Mac's VM, builds the runtime, bundles the app with Metro and Hermes, starts it and prints its logs. `--bundle <file.hbc>` starts a ready bundle instead, with the `assets` folder beside it; `--no-logs` returns once the app is up; `--level` works as for `rn-tizen run`; `--tv <year>` behaves as [a TV of that year](#as-a-tv-of-a-model-year). The logs come in on the instance's own port; `--log-port` picks another. |
| `view` | Opens the live screen and remote of the running app. |
| `screenshot [--out <file.png>]` | Saves the screen as a PNG and prints the path. Default `~/.cache/react-native-tizen/simulator/<instance>/screenshot.png`. |
| `key <key>...` | Presses remote keys in order: `key Down Down Enter`. |
| `push <file> <path>` | Copies a file into the app's data, where `expo-file-system` finds it at `Paths.document`: a session to start signed in, a database to start from. The app need not run; one that read the file already reads it again after `restart`. |
| `pause`, `resume` | Sends the app to the background and back: `AppState` changes as on a TV. |
| `open-url <url>` | Delivers a deep link, as the TV does when another app opens this one. |
| `tile <url>` | Delivers a deep link as a Smart Hub preview tile press does: `SmartHubPreview.launchedFromTile` turns true. The simulator has no Smart Hub, so `SmartHubPreview.set` answers `published: false`. |
| `voice <json>` | Hands the app one voice command as the TV's shell builds it after Samsung's voice service (`'{"type":"selectTitle","title":"Dune"}'`, `'{"type":"skip","seconds":30}'`, `'{"type":"search","utterance":"blade runner"}'`), and logs the app state and content context it would answer. The simulator has no voice service, so `Voice.isAvailable` stays false. |
| `restart` | Starts the staged app again, without rebuilding, with `--tv <year>` as [a TV of that year](#as-a-tv-of-a-model-year). |
| `build` | Rebuilds the app's native runtime only, after a change in `runtime/`; `restart` then runs it. Apps with the same native libraries share it (see [Runtime builds](#runtime-builds)). |
| `logs [-f] [-n <lines>]` | Prints the app's stdout and stderr, and follows them with `-f`. |
| `crash` | Prints the backtrace of every thread at the instance's last native crash, with file and line. |
| `perf [--duration <s>] [--out <file>]` | Prints the app's frame times, thread load and heap every second, then a summary, as [`rn-tizen perf`](../docs/cli.md#rn-tizen-perf) does, on the instance's log port. It needs an app `run` started without `--no-logs` (that one is a release build), and `run` no longer printing its logs. |
| `status` | Shows a Mac's VM, the runtime builds, then every instance: its app, its runtime, its screen, its live screen and its log port. |
| `pack [--out <dir>]` | Compiles that runtime and writes it as an archive for [other computers](#runtimes-built-elsewhere), unless it is published already. |
| `clean` | Deletes every runtime build no instance runs. |
| `stop` | Stops the instance's app, screen and live screen. Every other instance keeps running. |
| `delete` | Deletes a Mac's VM, everything built in it and every instance. On Linux, remove `~/rn-tizen-simulator`. |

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

The speed is the one of [the set in the benchmarks](../docs/benchmarks.md#the-simulator-at-a-tvs-speed),
whatever the year: no other year was measured. The launcher times a short loop
when it starts, so a faster or slower computer lands on the same speed, as long
as it has a processor to spare for each of the two threads.

### Remote keys

`key` and the live screen send the X keysym a Samsung remote produces, so the
host reads the key name it gets on a TV (see `runtime/host/src/input`):

| Key | Keysym |
| --- | --- |
| `Left` `Right` `Up` `Down` | the same |
| `Enter` (or `Ok`, `Select`) | `Return` |
| `Back`, `Exit`, `Info` | `XF86Back`, `XF86Exit`, `XF86Info` |
| `Play` `Pause` `PlayPause` `Stop` | `XF86AudioPlay` `XF86AudioPause` `XF86AudioPlayPause` `XF86AudioStop` |
| `Rewind` `FastForward` `Previous` | `XF86AudioRewind` `XF86AudioNext` `XF86AudioPrev` |
| `Red` `Green` `Yellow` `Blue` | `XF86Red` `XF86Green` `XF86Yellow` `XF86Blue` |

`FastForward` sends `XF86AudioNext`, as a Samsung remote's fast forward does. A
TV's next and previous chapter keys have no X keysym, so the simulator has no
`next`. Any other name goes through as a keysym, so `key Escape` presses Escape. When
Back leaves the app at its root screen, as on a TV, `restart` starts it again.

## Several instances

The simulator runs any number of apps side by side, one per **instance**, so
several people or agents test at once without pressing keys on each other's app.
Each instance has its own virtual screen and compositor, its own app process
and staged bundle, its own live screen and its own log port. `run` and `restart`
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

A name is 1 to 32 lowercase letters, digits, `-` or `_`. Its display and ports
come from the name alone: `default` takes slot 0, any other name slot
1 + FNV-1a(name) mod 999, and the slot `s` gives

| What | For slot `s` |
| --- | --- |
| Display | `:100+s` |
| Live screen | `40000+s` |
| Log port | `41000+s` |
| VNC | `42000+s` |

so `default` is display `:100`, `http://127.0.0.1:40000/` and log port 41000.
Two names can land on the same slot; the second to start then fails, naming the
first, and needs another name.

A Mac's VM mounts, read-only and at the same path, the deepest directory holding
this package, the app's react-native and Expo packages and its native
libraries. It refuses one that is `/`, your home directory or a directory
above it: keep the app and its `node_modules` in one project directory.

What instances share: the runtime build of each set of native libraries, and on
a Mac the VM and its mounts. A project no mount holds yet (another clone, another
worktree, an app with the package installed) gets its own mount beside the
others, which restarts the VM once and stops every instance in it; from then
on every project mounted runs without a restart. `limactl edit rn-tizen-sim`
removes a mount you no longer need.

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
- `status` names the build each instance runs. `shared` is the one build every
  instance ran before builds had keys, at `build/runtime`: an instance staged
  then keeps it, running or not, until its next `run`.
- After a build, the simulator keeps the 4 most recently used builds
  (`RN_TIZEN_SIMULATOR_RUNTIMES` changes the count, in the VM on a Mac) and deletes
  older ones, least recently used first, unless an instance is staged on one,
  one is building, or one was used in the last 30 minutes. `clean` deletes every
  build no instance is staged on and none is building, now. A build is about
  2 GB.

### Runtimes built elsewhere

Compiling takes minutes; a runtime another computer compiled is a 6 MB
download. An app says where its runtimes are published in the config plugin:

```json
["@kromatv/react-native-tizen", {
  "package": "com.example.myapp",
  "simulatorRuntimes": "https://github.com/example/myapp/releases/download/simulator-runtimes"
}]
```

`pack --out <dir>`, on a CI runner, compiles the app's runtime there and writes
`react-native-tizen-simulator-linux-<arch>-<fingerprint>.tar.gz`, to upload to
that place; it compiles nothing when the file is there already. `run` then
downloads it, on a Linux computer or into a Mac's VM, and that computer needs
none of the compilers.

- The fingerprint covers the content of every native source and codegen spec
  the runtime compiles, this package's, React Native's, Expo's and each native
  library's, and the processor. A change to any of them gives another file
  name, so `run` never starts an app on another runtime than its own.
- `run` compiles when nothing is published for the fingerprint, and goes on
  building an app this computer has built. `build` always compiles.
- The archive holds the runtime, its launcher and the compositor, with their
  symbols and no debug information: `crash` names functions, without files and
  lines.
- A runtime runs on the Ubuntu release it was compiled on, or a later one.

## Debugging

- **Logs.** `run` prints the app's logs as `rn-tizen run` does for a TV, from
  the same log stream. `logs` prints everything the app wrote to stdout and
  stderr, including native lines the stream does not carry.
- **Native crashes.** Every crash leaves a core, which systemd-coredump keeps
  where it runs and the instance's directory holds until the next start
  elsewhere. `crash` symbolizes the instance's last one with gdb, every thread,
  down to the file and line in `runtime/host`. `status` says which app crashed.
- **An FHD TV.** An app started with `RN_TIZEN_SIMULATOR_SCREEN_SIZE=1280x720`
  gets a 1280x720 window, so the logical 1920x1080 screen draws at 2/3 in the
  screen's top-left corner. No command sets it yet: start the instance's
  launcher by hand from `limactl shell rn-tizen-sim`, with the variables
  `guest/instance.sh` exports.
- **A debugger.** The runtime is built `RelWithDebInfo`.
  On a Mac, `limactl shell rn-tizen-sim` opens a shell in the VM. There,
  `gdb -p $(cat ~/rn-tizen-simulator/instances/<instance>/app.pid)` attaches to
  the running app.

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
| [`lima.yaml`](lima.yaml) | A Mac's VM: Ubuntu 26.04 LTS for aarch64 under Apple's Virtualization framework (Lima `vz`), 8 CPUs, 12 GiB. It mounts the app's project root read-only and the `react-native-tizen` cache writable, both at their Mac paths, so a build sees the same absolute paths. |
| [`guest/`](guest) | The scripts the CLI runs, on Linux itself or in the VM. `provision.sh` installs the toolchain, EFL, Xvfb, x11vnc, noVNC and systemd-coredump, and runs again only when it changes; on Linux, `provision.sh --missing` names what the computer lacks. `pack-runtime.sh` and `install-runtime.sh` write and read the archive of a runtime. |
| [`../runtime/cmake/Simulator.cmake`](../runtime/cmake/Simulator.cmake) | With `-DRN_TIZEN_SIMULATOR=ON`, the runtime builds natively on Linux: `TizenNativeAPI` and `target_link_tizen_libraries()` come from Ubuntu's EFL and libcurl plus the shims, so `runtime/host` builds unchanged. |
| [`shims/`](shims) | The Tizen APIs Linux has no equivalent for: `dlog` writes to stderr, `system_info` answers as a 1920x1080 Tizen 9.0 TV named `Simulator` (or at `RN_TIZEN_SIMULATOR_SCREEN_SIZE`, such as `1280x720`, and with `RN_TIZEN_SIMULATOR_PLATFORM_VERSION`), `app_get_data_path` and `app_get_cache_path` return the instance's own directories in the VM, `app_get_resource_path` the staged app, `ui_app_exit` quits the main loop, `eext_win_keygrab_set` succeeds (the window always has the focus). |
| [`launcher/`](launcher) | Replaces the TV's .NET shell (`../shell`): starts Elementary, creates the host once the main loop runs, and reads `pause`, `resume`, `open-url`, `tile`, `voice` and `exit` from a control FIFO. |
| [`compositor/`](compositor) | Stands in for the TV's compositor on the virtual screen: shows the app's window fullscreen and focused, and blends it over the video's window, the TV's video plane. |
| [`viewer/`](viewer) | The live screen: a page served by websockify, drawing the screen with noVNC from x11vnc, with the remote beside it. Lima forwards its port to a Mac. On Linux it needs three more packages: `x11vnc`, `novnc` and `websockify`. |
| [`../src/simulator/`](../src/simulator) | The CLI side: it runs the scripts, through `limactl` on a Mac, stages the bundle as a TV package's `res` directory, and reads what the guest scripts report. |

Each instance's screen is Xvfb with that compositor. Builds stay on
Linux's disk, the VM's on a Mac, under `~/rn-tizen-simulator/build`, behind
ccache, and each instance's files under
`~/rn-tizen-simulator/instances/<instance>`, with the key of the build it runs
in `runtime`.

## Prerequisites and footprint

- Linux, x86-64 or aarch64, with the packages `run` asks for by their names on
  Debian and Ubuntu 24.04 or later; or an Apple silicon Mac with
  [Lima](https://lima-vm.io) 2.0 or later.
- About 8 GB of disk: the packages, a Mac's VM and one runtime build, and
  about 2 GB more per set of native libraries, four at most unless instances
  hold more. The VM disk is sparse and grows up to 60 GiB. `rn-tizen simulator
  clean` frees the builds no instance runs, `rn-tizen simulator delete` all
  of it.

## Limits

- **Not pixel identical to a TV.** Ubuntu's EFL 1.28 renders in software, with
  DejaVu and Noto fonts. A TV runs Samsung's EFL on Wayland with its own fonts
  and GPU, so anti-aliasing, font metrics and colour can differ, and a text bug
  in Samsung's EFL does not reproduce here.
- **No Samsung-only APIs.** Only the shims above exist, and `system_info` knows
  a handful of keys. A host change that links another Tizen library fails the
  configure, naming it, until it has a shim. No AVPlay, no Smart Hub, no voice.
- **Video is decoded by libmpv,** in a window under the app's, behind the same
  `player.h` calls a TV answers. It refuses the codecs no Samsung TV has a decoder
  for ([As a TV of a model year](#as-a-tv-of-a-model-year)), and otherwise
  decodes what FFmpeg decodes, so a file that plays here can still fail on a set:
  a container, a profile or a resolution its decoder does not take. Without libmpv, `player_create` fails and
  the player reports an error.
- **A TV's speed is an average.** `--tv` slows the two threads the app's code
  runs on. A TV's GPU, video decoder, memory and storage are not simulated.
- **64-bit, not armv7l.** 64-bit pointers and other atomics: a bug that only
  shows on a 32-bit TV does not reproduce here. The runtime links Ubuntu's
  shared libstdc++ and newer glibc, where a TV build carries its own libstdc++.
