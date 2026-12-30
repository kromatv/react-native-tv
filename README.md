<div align="center">

<br>

<picture>
<source media="(prefers-color-scheme: dark)" srcset="docs/readme/wordmark-dark.svg">
<img alt="react-native-tv" src="docs/readme/wordmark-light.svg" width="400">
</picture>

<h3>One React Native app, on every TV</h3>

<p>
Your Expo project builds for Apple TV, Android TV, Samsung Tizen and LG webOS.
<br>
On all four it runs natively, on Hermes and Fabric, with no browser underneath.
</p>

<p>
<a href="#get-started">Get started</a> ·
<a href="#packages">Packages</a> ·
<a href="#what-runs-today">What runs today</a> ·
<a href="packages/react-native-tizen#readme">Samsung</a> ·
<a href="packages/react-native-webos#readme">LG</a>
</p>

<picture>
<source media="(prefers-color-scheme: dark)" srcset="docs/readme/hero-night.webp">
<img alt="Four televisions on stands marked Android TV, webOS, Tizen and tvOS. All four show the same app, with the same tile in focus, and one remote lies in front of them" src="docs/readme/hero-day.webp" width="100%">
</picture>

<br>
<br>

<p>
<a href="https://www.npmjs.com/package/@kromatv/react-native-tv"><img alt="npm" src="https://img.shields.io/npm/v/@kromatv/react-native-tv?label=npm&color=ff5212"></a>
<a href="https://github.com/kromatv/react-native-tv/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/kromatv/react-native-tv/actions/workflows/ci.yml/badge.svg?branch=main"></a>
<img alt="React Native 0.88 (react-native-tvos)" src="https://img.shields.io/badge/React%20Native-0.88%20(react--native--tvos)-2b4c8c">
<img alt="Expo SDK 58" src="https://img.shields.io/badge/Expo%20SDK-58-2b4c8c">
<a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-6fa08b"></a>
</p>

<p>
<a href="https://kroma.tv"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/readme/made-by-dark.svg"><img alt="Made and maintained by KROMA" src="docs/readme/made-by-light.svg" height="19"></picture></a>
</p>

</div>

## No browser on the TV

<p><picture>
<source media="(prefers-color-scheme: dark)" srcset="docs/readme/stack-night.webp">
<img alt="An app taken apart, layer after layer: your app, Hermes with its bytecode, React Native as a woven fabric, a host drawn by EFL or Skia, and the TV that shows the app" src="docs/readme/stack-day.webp" width="100%">
</picture></p>

A React Native app usually reaches a Samsung or LG TV through react-native-web,
as a web page in the TV's browser engine. That is a second renderer to build and
test for, with its own layout, input and performance.

Here the app runs as it does on a phone:

- **Your app** ships as Hermes bytecode. It is the same project and the same
  `app.json`, and `Platform.OS` says `'tizen'` or `'webos'`.
- **Hermes** runs it on the TV.
- **React Native**'s own C++ core lays it out: Fabric, TurboModules and Yoga.
- **A native host** draws it, with EFL on a Samsung TV and with Skia on
  OpenGL ES on an LG one.

Apple TV and Android TV come from
[react-native-tvos](https://github.com/react-native-tvos/react-native-tvos),
which is set up along with the other two.

## Working on a TV app

<table>
<tr>
<td width="50%" valign="top">
<p><picture>
<source media="(prefers-color-scheme: dark)" srcset="docs/readme/key-night.webp">
<img alt="A keyboard with its t key pressed, in front of a TV that shows the app" src="docs/readme/key-day.webp" width="100%">
</picture></p>
<b>Press <code>t</code></b><br>
In <code>npx expo start</code>, one key opens the app on the TV you used last. Fast Refresh, <code>console.log</code> and React Native DevTools work on the TV itself.
</td>
<td width="50%" valign="top">
<p><picture>
<source media="(prefers-color-scheme: dark)" srcset="docs/readme/remote-night.webp">
<img alt="A remote in front of five tiles. The focus has jumped from the first to the second, then to the third" src="docs/readme/remote-day.webp" width="100%">
</picture></p>
<b>One press, one event</b><br>
The remote works as it does on Apple TV: <code>useTVEventHandler</code> gets each press, a held key sends <code>longSelect</code>, and Back reaches <code>BackHandler</code>. LG's pointer hovers and clicks.
</td>
</tr>
<tr>
<td valign="top">
<p><picture>
<source media="(prefers-color-scheme: dark)" srcset="docs/readme/video-night.webp">
<img alt="A film on a TV, and in front of it a sheet of glass with the player's buttons and subtitles" src="docs/readme/video-day.webp" width="100%">
</picture></p>
<b>Video on the TV's own player</b><br>
<code>expo-video</code> plays on the TV's media hardware, on a plane under your app, with audio and subtitle tracks to choose from.
</td>
<td valign="top">
<p><picture>
<source media="(prefers-color-scheme: dark)" srcset="docs/readme/sim-night.webp">
<img alt="A laptop with a TV and its remote standing out of the screen" src="docs/readme/sim-day.webp" width="100%">
</picture></p>
<b>A TV on your computer</b><br>
The simulators run the same runtime, as normal programs on macOS, Linux and Windows. Drive either one by hand, from a script or in CI.
</td>
</tr>
</table>

## Get started

In an Expo app that runs on
[react-native-tvos](https://github.com/react-native-tvos/react-native-tvos):

```sh
npm install @kromatv/react-native-tv
```

One entry in `app.json` configures every TV platform and sets Metro up:

```json
{
  "expo": {
    "plugins": [["@kromatv/react-native-tv", { "package": "tv.example.app" }]]
  }
}
```

Then run the app on a TV:

```sh
npx rn-tv run:tizen --device 192.168.1.50
npx rn-tv run:webos --device 192.168.1.51
```

Building for a TV needs that platform's toolchain. The guides for
[Samsung](packages/react-native-tizen#quick-start) and
[LG](packages/react-native-webos#quick-start) say what to install, and
[react-native-tv](packages/react-native-tv#readme) has every option of the
shared setup, with `run:tizen` and `run:webos` inside Expo CLI.

## Packages

| Package | What it does | npm |
|---|---|---|
| [`@kromatv/react-native-tv`](packages/react-native-tv) | The one dependency an app adds. It brings the two below and sets every TV up | [![npm](https://img.shields.io/npm/v/@kromatv/react-native-tv?label=npm&color=ff5212)](https://www.npmjs.com/package/@kromatv/react-native-tv) |
| [`@kromatv/react-native-tizen`](packages/react-native-tizen) | Samsung TVs. A small .NET app, which Samsung's store accepts, loads a native library with Hermes, React Native's C++ core and the EFL host | [![npm](https://img.shields.io/npm/v/@kromatv/react-native-tizen?label=npm&color=ff5212)](https://www.npmjs.com/package/@kromatv/react-native-tizen) |
| [`@kromatv/react-native-webos`](packages/react-native-webos) | LG TVs. One native executable with Hermes, React Native's C++ core and the Skia host | [![npm](https://img.shields.io/npm/v/@kromatv/react-native-webos?label=npm&color=ff5212)](https://www.npmjs.com/package/@kromatv/react-native-webos) |

The two platform packages also work on their own. An app that targets only
Samsung TVs can depend on `@kromatv/react-native-tizen` and nothing else from
here.

## What runs today

All three packages are alphas.

| | Builds for | Has run on |
|---|---|---|
| Samsung | Tizen 6.0 to 10.0, TVs from 2021 on | The Frame (2024), Tizen 9.0 |
| LG | webOS TV 4 and later, TVs from 2018 on | Two TVs of LG's Cloud Test Lab, webOS 24 and webOS 25 |
| Steam Deck, Linux computers | SteamOS 3.8 and later, x86-64 Linux with glibc 2.35 (Ubuntu 22.04, Debian 12) | A simulated screen, on SteamOS's own libraries; no Deck yet |
| Windows computers | Windows 10 and 11, x86-64 | GitHub's Windows machines, with no graphics card |
| Mac computers | macOS 14 and later, Apple silicon | GitHub's Macs |
| Apple TV, Android TV | What react-native-tvos supports | See [react-native-tvos](https://github.com/react-native-tvos/react-native-tvos) |

On Samsung and LG there is no native focus engine yet: the app keeps the focused
item in its state and moves it on remote events. Each package's README lists the
other gaps, and what was checked on a TV or only in a simulator:
[Samsung](packages/react-native-tizen#status), [LG](packages/react-native-webos#status).
The LG package builds the apps for computers:
[Steam Deck and Linux](packages/react-native-webos/docs/linux.md), one file,
[Windows](packages/react-native-webos/docs/windows.md), an installer, and
[Mac](packages/react-native-webos/docs/macos.md), a disk image.

## Develop

```sh
git clone https://github.com/kromatv/react-native-tv.git
cd react-native-tv
bun install
bun run typecheck && bun run test && bun run check
```

[CONTRIBUTING.md](CONTRIBUTING.md) covers pull requests and releases.
`AGENTS.md`, here and in each package, has the rules a change follows.

## History

These packages come from [KROMA](https://kroma.tv), a streaming service you host
yourself, which builds its own TV app with them.

The Tizen and webOS packages were developed in `kromatv/react-native-tizen`
and `kromatv/react-native-webos` until November 2026. Their commits are in this
repository's history. Those two repositories no longer exist: a reference such
as `kromatv/react-native-tizen#84` in a commit or a changelog names one of
their pull requests, which can no longer be opened.

## License

[MIT](LICENSE). Apple TV, Android TV, Samsung, Tizen, LG and webOS are
trademarks of their owners, who have no part in this project.
