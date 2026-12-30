# Windows computers

What the `windows` platform builds on: Windows 10 and 11 on x86-64, SDL's
window there, ANGLE, and what an installer for one user may do. Read it before
touching `src/windows/`, `runtime/windows/app/`, `runtime/mpv/windows.sh`, or a
file of `runtime/host` whose name ends in `Windows`.

"Read" below means read in the source it links, at the version this package
pins. Nothing here is verified on a real computer until a row says so.

## 1. The system

| Fact | How it is known |
|---|---|
| Windows 11 is Windows 10.0 with a build of 22000 or more; nothing else in the version tells them apart | documented, [Windows 11 release information](https://learn.microsoft.com/en-us/windows/release-health/windows11-release-information) |
| `GetVersionEx` answers for what the program's manifest declares; `RtlGetVersion` answers the truth | documented, [RtlGetVersion](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-rtlgetversion) |
| The maker and model are the values `SystemManufacturer` and `SystemProductName` of `HKLM\HARDWARE\DESCRIPTION\System\BIOS` | not documented; Wine fills the same values |
| `FOLDERID_LocalAppData` is `%LOCALAPPDATA%`, where a program keeps data of this user on this computer; `FOLDERID_UserProgramFiles` is `%LOCALAPPDATA%\Programs`, for a program installed for one user | documented, [KNOWNFOLDERID](https://learn.microsoft.com/en-us/windows/win32/shell/knownfolderid) |
| A windowed program has no standard output: its handles are not set | documented, [GetStdHandle](https://learn.microsoft.com/en-us/windows/console/getstdhandle) |
| The file of a program that runs cannot be deleted or replaced | documented, [DeleteFile](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-deletefilew) |
| A named mutex exists for as long as a program holds it, so the second copy of a program finds the first by it: `CreateMutex` succeeds and `GetLastError` is `ERROR_ALREADY_EXISTS`. `Local\` keeps it to this user's session | documented, [CreateMutex](https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-createmutexw) |
| `SetForegroundWindow` works for the program its user just started, which may give its turn to another window | documented, [SetForegroundWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setforegroundwindow) |

## 2. The window

SDL 3, `src/video/windows`:

| Fact | How it is known |
|---|---|
| A window's size and place are in pixels on Windows and X11, in points on a Mac and Wayland. `SDL_GetDisplayContentScale` is how many pixels make a point on the first two, and 1 on the others | documented, [README-highdpi](https://github.com/libsdl-org/SDL/blob/release-3.4.x/docs/README-highdpi.md) |
| While its user drags or resizes the window, Windows runs a loop of its own inside SDL's `SDL_PumpEvents`. SDL sets a timer there and sends `SDL_EVENT_WINDOW_EXPOSED` with `data1` 1 at each tick, which only an event watch sees before the drag ends | read, `SDL_windowsevents.c`, `WM_ENTERSIZEMOVE` and `WM_TIMER`, and `SDL_OnWindowLiveResizeUpdate` |
| ANGLE compares its framebuffer with the window in `eglSwapBuffers`, once the picture is shown, and in `eglWaitNative`: without the second, the first picture after a resize is drawn at the old size, and stays when nothing else moves | read, ANGLE's [`SurfaceD3D.cpp`](https://github.com/google/angle/blob/main/src/libANGLE/renderer/d3d/SurfaceD3D.cpp), `checkForOutOfDateSwapChain`, and `DisplayD3D::waitNative`; seen under Wine |
| SDL says that a window is minimized on Windows, and never that other windows hide it: only macOS, Wayland and an X server send `SDL_EVENT_WINDOW_OCCLUDED` | read, `SDL_windowsevents.c`, `SDL_cocoawindow.m`, `SDL_waylandwindow.c`, `SDL_x11events.c` |
| The icon of the window is the first icon resource of the program | read, `SDL_windowsevents.c`, `SDL_RegisterApp` |
| `SDL_RegisterApp` names the window's class, by which another program finds the window | read, the same |
| Built without `SDL_OPENGL`, SDL makes its contexts with EGL and loads `libEGL.dll` from beside the program | read, `SDL_windowsopengles.c` |
| Windows 11 gives round corners to a window that asks for them with `DWMWA_WINDOW_CORNER_PREFERENCE`, one with no frame included; Windows 10 has none | documented, [Apply rounded corners](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/ui/apply-rounded-corners) |
| A title bar is light, whatever the system's theme is, unless its window asks for a dark one with `DWMWA_USE_IMMERSIVE_DARK_MODE`, which works under the light theme too. SDL sets it from the system's theme, when it makes the window and again after `SDL_EVENT_SYSTEM_THEME_CHANGED` was queued | documented, [Support Dark and Light themes](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/ui/apply-windows-themes); read, `SDL_windowswindow.c` and `SDL_windowsevents.c`, `WM_SETTINGCHANGE`; the light theme seen on Windows Server 2025, on 2026-12-30 |

## 3. The program and its installer

| Fact | How it is known |
|---|---|
| Windows shows the name of a program from `FileDescription` in its version resource, and its version from `FILEVERSION`, four numbers of 16 bits | documented, [VERSIONINFO](https://learn.microsoft.com/en-us/windows/win32/menurc/versioninfo-resource) |
| An `.ico` may hold a PNG for each size since Windows Vista | documented, [Icons](https://learn.microsoft.com/en-us/windows/win32/uxguide/vis-icons) |
| Windows lists a program its user can remove from the values of `HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\<id>`: `DisplayName`, `DisplayVersion`, `DisplayIcon`, `UninstallString`, `QuietUninstallString`, `EstimatedSize` in KiB | documented, [Uninstall registry key](https://learn.microsoft.com/en-us/windows/win32/msi/uninstall-registry-key) |
| An installer nobody signed shows "Windows protected your PC" until enough people opened it: More info, then Run anyway | documented, [SmartScreen reputation](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation) |
| Installing for one user under `%LOCALAPPDATA%\Programs` asks for no administrator | documented, with the folder above |
| NSIS unpacks an installer compressed as one block before its first line runs, behind a window that says so; without `/SOLID`, each file is unpacked where the script takes it | documented, [SetCompressor](https://nsis.sourceforge.io/Reference/SetCompressor); the window seen under Wine |

### The .msi

| Fact | How it is known |
|---|---|
| Two packages are versions of one product when they have the same `UpgradeCode`; `RemoveExistingProducts` then takes the others away | documented, [Major upgrades](https://learn.microsoft.com/en-us/windows/win32/msi/major-upgrades) |
| A version counts by its first three numbers, below 256, 256 and 65536 | documented, [ProductVersion](https://learn.microsoft.com/en-us/windows/win32/msi/productversion) |
| `UILevel` is 5 when a person opens the package, 2 under `/qn`, 3 under `/qb` | documented, [UILevel](https://learn.microsoft.com/en-us/windows/win32/msi/uilevel) |
| `msiexec /a` with `TARGETDIR` unpacks a package and installs nothing, with no administrator where the directory needs none | documented, [Administrative installation](https://learn.microsoft.com/en-us/windows/win32/msi/administrative-installation) |
| A custom action that returns `ERROR_NO_MORE_ITEMS` ends the installation there, as one that went well | documented, [Custom action return values](https://learn.microsoft.com/en-us/windows/win32/msi/custom-action-return-values) |
| While a custom action of the interface sequence runs, Windows Installer keeps a window of its own, titled with the `ProductName`, that says to wait | seen on Windows Server 2025 |
| `MsiEnumRelatedProducts` names the installed products of one `UpgradeCode` | documented, [MsiEnumRelatedProducts](https://learn.microsoft.com/en-us/windows/win32/api/msi/nf-msi-msienumrelatedproductsw) |
| A program opens in front only when the one in front, or the last to get a key or a click, started it or allowed it with `AllowSetForegroundWindow`; what was allowed is lost at the next key or click in another window. The installer's window opens the app itself and closes after | documented, [SetForegroundWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setforegroundwindow); seen on Windows Server 2025, on 2026-12-30: allowed and opened after the window had closed, the app of a package came up behind another in one trial of several |

## 4. Video

mpv 0.41 draws into a texture of ours through its render API, on a context that
shares the window's ([`MpvGlFrames`](../../runtime/host/expo/modules/video/MpvGlFrames.h)).

| Fact | How it is known |
|---|---|
| `d3d11-egl` decodes with Direct3D 11 on the device ANGLE draws with, and binds the picture as a texture: nothing goes through the processor's memory | read, mpv's [`hwdec_d3d11egl.c`](https://github.com/mpv-player/mpv/blob/v0.41.0/video/out/opengl/hwdec_d3d11egl.c) |
| ANGLE keeps one Direct3D 11 context for a whole display, and what it last set there per display, not per OpenGL context: it forgets that only in `eglMakeCurrent`, when the context or a surface changes. Two contexts drawing in turns on two threads, each current once, draw with each other's state | read, ANGLE's [`StateManager11::onMakeCurrent`](https://github.com/google/angle/blob/main/src/libANGLE/renderer/d3d/d3d11/StateManager11.cpp) and `egl_stubs.cpp`, `MakeCurrent`; seen under Wine: the window kept its last picture from the first frame of a film |
| Built for Chromium, as Electron's is, ANGLE does not lock contexts that share their objects either: "the client need to use gl calls in a threadsafe way" | read, `angle_enable_share_context_lock` in its [`BUILD.gn`](https://github.com/google/angle/blob/main/BUILD.gn) |
| So a film is drawn on the main thread, in its own context made current for that ([`GlWorker`](../../runtime/host/expo/modules/video/GlWorker.h)) | decided from the two rows above |
| mpv compiles it when `EGL/eglext.h` has `EGL_D3D_TEXTURE_2D_SHARE_HANDLE_ANGLE` and `EGL/eglext_angle.h` declares `PFNEGLCREATEDEVICEANGLEPROC`. Khronos's headers, which SDL carries, have the first; the second is ANGLE's own file, which `runtime/mpv/eglext_angle.h` stands in for | read, mpv's `meson.build`, `egl-angle` |
| It loads `libEGL.dll` itself, so it needs no import library of ANGLE's | read, mpv's `angle_dynamic.c` |
| Mbed TLS 3.6 has mutexes for POSIX threads only, which llvm-mingw brings as winpthreads | read, `mbedtls/threading.h` |
| Windows has no `iconv`, which mpv needs for the subtitles of old files: win-iconv, in the public domain, is one over Windows' own conversions | read, its `readme.txt` |

### What plays

| Fact | How it is known |
|---|---|
| A program with no package gets the media controls of its window from `ISystemMediaTransportControlsInterop::GetForWindow` | documented, [GetForWindow](https://learn.microsoft.com/en-us/windows/win32/api/systemmediatransportcontrolsinterop/nf-systemmediatransportcontrolsinterop-isystemmediatransportcontrolsinterop-getforwindow) |
| Their position is to be told about every five seconds while a film plays, and at each pause and jump | documented, [System Media Transport Controls](https://learn.microsoft.com/en-us/windows/apps/develop/media-playback/system-media-transport-controls) |
| Their buttons are not pressed on the program's main thread | documented, the same |
| Windows then names the film to every other program, and carries their pause, move and play to the app | seen on Windows Server 2025, 2026-12-30, by `scripts/check-now-playing.ps1` |
| Whether a media key also reaches the window in front as a key is not documented: `MediaKeyOnce` lets only the first of the two through | open, see section 6 |
| `CreateRandomAccessStreamOnFile` opens a file as the stream their picture is read from | documented, [CreateRandomAccessStreamOnFile](https://learn.microsoft.com/en-us/windows/win32/api/shcore/nf-shcore-createrandomaccessstreamonfile) |

### Picture in picture

| Fact | How it is known |
|---|---|
| One OpenGL context draws in two windows of SDL in turns, made current with each. Its swap interval belongs to the window it is current with, so the small one waits for no display and the app keeps its frames | documented, [SDL_GL_SetSwapInterval](https://wiki.libsdl.org/SDL3/SDL_GL_SetSwapInterval), [eglSwapInterval](https://registry.khronos.org/EGL/sdk/docs/man/html/eglSwapInterval.xhtml); seen on Linux and on macOS 26.7, on 2026-12-30 |
| The first click on a window that is not in front only brings it there, unless `SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH` is set | documented, [the hint](https://wiki.libsdl.org/SDL3/SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH) |
| Wayland lets no window of an app place itself or stay above the others, and gives the pointer's place only over the app's own windows: there the compositor moves and resizes the small one, from what `SDL_SetWindowHitTest` answers | documented, [SDL, README-wayland](https://github.com/libsdl-org/SDL/blob/main/docs/README-wayland.md) |

## 5. Updates

| Fact | How it is known |
|---|---|
| A `.minisig` file has four lines: a comment, base64 of `ED`, the 8 bytes of the key's id and an Ed25519 signature of the file's BLAKE2b-512 digest; then `trusted comment: ` and its text, and base64 of an Ed25519 signature of the first signature followed by that text. `Ed` in place of `ED` marks a signature of the whole file, which new programs do not take | documented, [minisign](https://jedisct1.github.io/minisign/) |
| A public key is base64 of `Ed`, the key's id and the 32 bytes of the key, so it starts with `RW` | documented, the same |
| minisign 2.0 makes an SLH-DSA key unless `-E` asks for Ed25519: the key starts with `U0`, the signature is a `.minisig2` of 10 KB, and minisign 0.12 reads neither. It signs with an older Ed25519 key as before | documented, [its README](https://github.com/jedisct1/minisign#generating-a-key-pair); seen with 2.0.1 |
| Tauri's feed holds `version`, and for each of `platforms`, named such as `windows-x86_64`, a `url` and a `signature`: the content of the `.sig` file, which is base64 of a minisign file | documented, [Updater, static JSON](https://v2.tauri.app/plugin/updater/#static-json-file); the base64 read in a feed Tauri's own tools wrote |
| Tauri's signer writes `timestamp:`, `file:` and `version:` in the trusted comment, a tab between them | read in the same feed |
| `GetSystemMetrics(SM_SHUTTINGDOWN)` is not 0 while the session ends | documented, [GetSystemMetrics](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsystemmetrics) |
| GitHub's API refuses a request with no `User-Agent`, and sends the file of a release, not its description, to one with `Accept: application/octet-stream` | documented, [Getting started](https://docs.github.com/en/rest/using-the-rest-api/getting-started-with-the-rest-api), [Release assets](https://docs.github.com/en/rest/releases/assets#get-a-release-asset) |
| An uninstaller made by NSIS copies itself and returns at once; with `_?=<its directory>` last on its command line it works from where it is, so it can be waited for and leaves its own file | documented, [NSIS, Uninstaller usage](https://nsis.sourceforge.io/Docs/Chapter3.html#installerusageuninstaller) |
| Tauri's installer writes `UninstallString`, in quotes, under `HKCU\...\Uninstall\<productName>`, and its uninstaller deletes a shortcut only when it opens the old program | read in the source, [installer.nsi](https://github.com/tauri-apps/tauri/blob/dev/crates/tauri-bundler/src/bundle/windows/nsis/installer.nsi) |
| Tauri's updater ends its app, then starts the new installer with `/P /UPDATE /R /ARGS` and the app's own arguments | read in the source, [updater.rs](https://github.com/tauri-apps/plugins-workspace/blob/v2/plugins/updater/src/updater.rs); an installer of ours started so replaced an app of Tauri's under Wine, on 2026-12-30 |

## 6. What only a real computer can tell

- That each codec decodes on the graphics card of Intel, AMD and NVIDIA.
- Smoothness, with a display of more than 60 Hz.
- What SmartScreen says to somebody who downloads the installer.
- Which name Windows writes above the film in its media controls, and whether a media
  key comes twice with the app in front.
