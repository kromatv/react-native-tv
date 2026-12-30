# Mac computers

What the `macos` platform builds on: macOS 14 and later on Apple silicon, SDL's
window there, ANGLE over Metal, and what an app outside the App Store may do.
Read it before touching `src/macos/`, `runtime/mpv/macos.sh`,
`runtime/mpv/hwdec_mac_gl.c`, or a file of `runtime/host` whose name ends in
`Mac`.

"Read" below means read in the source it links, at the version this package
pins.

## 1. The system

| Fact | How it is known |
|---|---|
| `sysctlbyname("kern.osproductversion")` is the version of macOS, such as `14.7` | read, XNU's [`kern_sysctl.c`](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/kern/kern_sysctl.c) |
| What Apple sells a Mac as, such as `MacBook Air (13-inch, M3, 2024)`, is the data `product-name` of `IODeviceTree:/product` in the I/O registry, ended by a zero byte. `hw.model` is an identifier such as `Mac15,12` | not documented; `ioreg -p IODeviceTree -n product` shows it |
| `SCDynamicStoreCopyComputerName` answers the name its owner gave the Mac, with no question asked of them | documented, [SCDynamicStoreCopyComputerName](https://developer.apple.com/documentation/systemconfiguration/scdynamicstorecopycomputername(_:_:)) |
| The system runs one copy of an app: opened again, it brings its window to the front. `open -n` starts another one | documented, `man open` |
| `dlopen` with a leaf name looks in the `LC_RPATH` directories of the image that calls it, so a library in `Contents/Frameworks` is found by its name alone | documented, [`dlopen(3)`](https://github.com/apple-oss-distributions/dyld/blob/main/doc/man/man3/dlopen.3); seen, SDL opens `libEGL.dylib` so |
| From macOS 15, an app that looks for devices on the local network asks its user first, and shows the text of `NSLocalNetworkUsageDescription` | documented, [TN3179](https://developer.apple.com/documentation/technotes/tn3179-understanding-local-network-privacy) |

## 2. The window

SDL 3, `src/video/cocoa`:

| Fact | How it is known |
|---|---|
| A window's size and place are in points; `SDL_GetWindowSizeInPixels` and the display scale give pixels | documented, [README-highdpi](https://github.com/libsdl-org/SDL/blob/release-3.4.x/docs/README-highdpi.md) |
| A wheel event says `hasPreciseScrollingDeltas` when it comes from a trackpad or a Magic Mouse: its deltas are points then, and lines of a wheel otherwise, which macOS speeds up itself | documented, [hasPreciseScrollingDeltas](https://developer.apple.com/documentation/appkit/nsevent/hasprecisescrollingdeltas) |
| SDL sends a tenth of those points, or the lines, in the same fields, positive to the right and up, and says nowhere which. It does so inside the system's own event, so `NSApp.currentEvent` tells an event watch | read, `SDL_cocoamouse.m`, `Cocoa_HandleMouseWheel` |
| Browsers scroll 40 points for a line of a wheel, and exactly what the fingers do on a trackpad | read, Chromium's [`web_input_event_builders_mac.mm`](https://github.com/chromium/chromium/blob/main/components/input/web_input_event_builders_mac.mm), `kScrollbarPixelsPerCocoaTick` |
| An app with no menu of its own gets SDL's: Hide with Command and H, Quit with Q, Close with W, Minimize with M, and Toggle Full Screen | read, `SDL_cocoaevents.m`, `CreateApplicationMenus` |
| Quit in that menu, in the Dock's, and a Mac that shuts down end in `SDL_EVENT_QUIT` | read, the same, `terminate:` |
| Built without `SDL_OPENGL`, SDL makes its contexts with EGL and loads `libEGL.dylib` and `libGLESv2.dylib` by those names | read, `SDL_cocoaopengles.m` and `SDL_egl.c` |
| ANGLE draws with OpenGL on a Mac, Apple's own, unless `ANGLE_DEFAULT_PLATFORM` is `metal`. Apple's is deprecated since macOS 10.14, and its software renderer crashed on mpv's shaders | read, ANGLE's [`Display.cpp`](https://github.com/google/angle/blob/main/src/libANGLE/Display.cpp), `GetDisplayTypeFromEnvironment`; documented, [macOS Mojave 10.14 release notes](https://developer.apple.com/documentation/macos-release-notes/macos-mojave-10_14-release-notes); the crash seen on GitHub's Mac, 2026-12-30 |
| SDL says `SDL_EVENT_WINDOW_OCCLUDED` once the system shows no part of the window, behind another one, on another desktop or in the Dock, and `SDL_EVENT_WINDOW_EXPOSED` when it does again; `SDL_WINDOW_OCCLUDED` stays set in between | read, `SDL_cocoawindow.m`, `windowDidChangeOcclusionState:`; documented, [occlusionState](https://developer.apple.com/documentation/appkit/nswindow/occlusionstate-swift.property) |
| The screen of a Mac may show 120 pictures a second. An app that moves one large picture without end took 37% of a core there while nobody touched it, behind other windows too | seen, 2026-12-30 |
| A window's `appearance` colors its title bar, and wins over the system's theme | documented, [appearance](https://developer.apple.com/documentation/appkit/nsappearancecustomization/appearance) |
| Option chooses the third character of a key, as AltGr does elsewhere, and SDL's keymap has it | read, `SDL_cocoakeyboard.m`, `UpdateKeymap` |

## 3. The app and its signature

| Fact | How it is known |
|---|---|
| An `.app` is a directory: `Contents/Info.plist`, `MacOS/` with the program, `Frameworks/` with its libraries, `Resources/` with the rest | documented, [Placing content in a bundle](https://developer.apple.com/documentation/bundleresources/placing-content-in-a-bundle) |
| Apple silicon runs no program without a signature; one with no name on it (`codesign --sign -`) is enough on the Mac that made it | documented, `man codesign`, and the [release notes of macOS 11](https://developer.apple.com/documentation/macos-release-notes/macos-big-sur-11_0_1-universal-apps-release-notes) |
| The code inside an app is signed first, since the signature of the app covers it | documented, [TN2206](https://developer.apple.com/library/archive/technotes/tn2206/_index.html) |
| An app downloaded with a browser opens only when it is signed with a Developer ID and notarized, which needs the hardened runtime | documented, [Notarizing macOS software](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution) |
| With the hardened runtime a program loads only libraries signed by Apple or by its own team | documented, [Disable Library Validation](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.security.cs.disable-library-validation) |

## 4. Video

mpv 0.41 draws into a texture of ours through its render API, on a context that
shares the window's ([`MpvGlFrames`](../../runtime/host/expo/modules/video/MpvGlFrames.h)).

| Fact | How it is known |
|---|---|
| mpv shows the pictures of VideoToolbox through `CGLTexImageIOSurface2D`, which is Apple's own OpenGL, so it shows none on ANGLE | read, mpv's [`hwdec_mac_gl.c`](https://github.com/mpv-player/mpv/blob/v0.41.0/video/out/hwdec/hwdec_mac_gl.c) |
| ANGLE takes an IOSurface as a pbuffer, one plane at a time, and binds it as a texture: nothing goes through the processor's memory | documented, [`EGL_ANGLE_iosurface_client_buffer`](https://github.com/google/angle/blob/main/extensions/EGL_ANGLE_iosurface_client_buffer.txt) |
| Its formats for a film's planes are `GL_RED` and `GL_RG`, with `GL_UNSIGNED_BYTE` for 8 bits and `GL_UNSIGNED_SHORT` for 10 | read, ANGLE's [`IOSurfaceSurfaceMtl.mm`](https://github.com/google/angle/blob/main/src/libANGLE/renderer/metal/IOSurfaceSurfaceMtl.mm) |
| The extension asks for `EGL_TEXTURE_RECTANGLE_ANGLE` on macOS, and the Metal renderer takes `EGL_TEXTURE_2D` alone: the target is what `EGL_BIND_TO_TEXTURE_TARGET_ANGLE` of the config says | read, ANGLE's [`DisplayMtl.mm`](https://github.com/google/angle/blob/main/src/libANGLE/renderer/metal/DisplayMtl.mm), `EGLDrawingBufferTextureTarget` |
| A pbuffer is at most 4096 pixels wide and high there | read, the same, `generateConfigs` |
| `runtime/mpv/hwdec_mac_gl.c` takes the place of mpv's file of that name for these four reasons | decided from the rows above |

### What plays

| Fact | How it is known |
|---|---|
| `MPNowPlayingInfoCenter` shows an app in Now Playing. On a Mac alone the app also sets its `playbackState` each time it starts or stops, "otherwise remote control functionality may not work as expected" | documented, [`playbackState`](https://developer.apple.com/documentation/mediaplayer/mpnowplayinginfocenter/playbackstate) |
| The system works the elapsed time out from the last one it was given and the rate | documented, [`MPNowPlayingInfoPropertyElapsedPlaybackTime`](https://developer.apple.com/documentation/mediaplayer/mpnowplayinginfopropertyelapsedplaybacktime) |
| The system then names the film as what plays, and its own pause and play reach the app | seen on macOS 26.7, 2026-12-30, by asking `MediaRemote` from `osascript` |
| The media keys and the buttons of headphones come as commands of `MPRemoteCommandCenter` | documented, [`MPRemoteCommandCenter`](https://developer.apple.com/documentation/mediaplayer/mpremotecommandcenter) |

### Picture in picture

| Fact | How it is known |
|---|---|
| A window is on every desktop with `NSWindowCollectionBehaviorCanJoinAllSpaces`, and over an app in full screen with `NSWindowCollectionBehaviorFullScreenAuxiliary` | documented, [`canJoinAllSpaces`](https://developer.apple.com/documentation/appkit/nswindow/collectionbehavior-swift.struct/canjoinallspaces), [`fullScreenAuxiliary`](https://developer.apple.com/documentation/appkit/nswindow/collectionbehavior-swift.struct/fullscreenauxiliary) |
| SDL tracks the pointer with `NSTrackingActiveAlways` for coming and going alone, not for moving, so an app behind another one asks where the pointer is | read, SDL's `src/video/cocoa/SDL_cocoawindow.m`, `updateTrackingAreas` |

The rest is that of [Windows](windows-computer.md#picture-in-picture).

## 5. Updates

| Fact | How it is known |
|---|---|
| `renamex_np` with `RENAME_SWAP` exchanges two directories in one step, on a file system that can, as APFS | documented, `man 2 rename` |
| The app that runs may be moved: its program and libraries stay open | seen, and what Tauri's updater relies on |
| An app opened from where a browser left it runs from a read-only copy elsewhere, so it cannot replace itself until its user moves it | documented, [TN2206](https://developer.apple.com/library/archive/technotes/tn2206/_index.html), Shipping your Signed Code |
| A file an app downloads itself carries no quarantine, unless its `Info.plist` has `LSFileQuarantineEnabled` | documented, [LSFileQuarantineEnabled](https://developer.apple.com/documentation/bundleresources/information-property-list/lsfilequarantineenabled) |
| Tauri's updater names the Mac `darwin-aarch64` in its feed, takes a `.tar.gz` of the `.app`, drops the first directory of each path in it, and exchanges the result with the running app | read in the source, [updater.rs](https://github.com/tauri-apps/plugins-workspace/blob/v2/plugins/updater/src/updater.rs) |

The feed and the signature are those of [Windows](windows-computer.md#5-updates).

## 6. What only a real computer can tell

- That each codec decodes on the media engine of each chip, AV1 on an M3 and later.
- Smoothness, with a display of 120 Hz.
- A film in high dynamic range on a display that shows it.
