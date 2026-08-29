# Hazard: Revenge

[![Build Status]][actions] [![Fuzzy Progress]][progress] [![Code Progress]][progress] 


An educational project for building a ***rev***erse ***eng***ineered ***e***ngine for the Korean real-time action RPG ***Hazard*** (해저드).

All Windows and DirectX calls are mapped to SDL3 calls (located in the `win2sdl` directory), preserving the original game logic while enabling cross-platform compatibility on systems that support SDL3.

**Note**: Game assets (`hazard.pak`, `visual.pak`, `music.pak`) are not included and must be obtained separately. 
If copying files directly from the CD, the filenames will be `_hazard.pa_`,  `_visual.pa_` and `_music.pa_`, and must be renamed first. 


[Build Status]: https://github.com/EuclidVsGauss/HazardRevenge/actions/workflows/build.yml/badge.svg
[actions]: https://github.com/EuclidVsGauss/HazardRevenge/actions/workflows/build.yml
[Code Progress]: https://decomp.dev/EuclidVsGauss/HazardRevenge.svg?mode=shield&measure=code&label=Exact
[Fuzzy Progress]: https://decomp.dev/EuclidVsGauss/HazardRevenge.svg?mode=shield&measure=fuzzy_match_percent&label=Fuzzy
[progress]: https://decomp.dev/EuclidVsGauss/HazardRevenge

## Features

- **32-bit → 64-bit port** — The engine is portable across 32-bit and 64-bit architectures.
- **Windowed or fullscreen** — Can be launched in either mode (see [Command-line flags](#command-line-flags) below).
- **Optional patches** — Optional patches are available in `src/hpp/HazardPatches.hpp` to toggle between English and Korean fonts, make intros skippable, and/or to address known bugs in the original game.
- **Cross-platform via SDL** — All DirectX calls are routed through SDL3, enabling the game to run on non-Windows platforms (macOS, Linux, Android, iOS). 

**Note:** Has not been thoroughly tested on all platforms. Feedback is welcome.

## Decompilation status
Fully playable. More than 95% of all bytes match the original code, and 210 out of 287 functions match exactly.

[<img src="https://decomp.dev/EuclidVsGauss/HazardRevenge.svg?w=512&h=256" width="512" height="256">][progress]

## Installation

The port runs on Windows, macOS, Linux, iOS, and Android. Game data is not included. You need `hazard.pak`, `visual.pak` and `music.pak` from the original game.

### Download (Windows, Linux, macOS)

Ready-made programs are on the [release page](https://github.com/EuclidVsGauss/HazardRevenge/releases):

| Package | System |
|---|---|
| `HazardRevenge-windows-x64.zip` | Windows (64-bit) |
| `HazardRevenge-linux-x64.tar.gz` | Linux (x86-64) |
| `HazardRevenge-linux-arm64.tar.gz` | Linux (ARM64) |
| `HazardRevenge-macos-arm64.tar.gz` | macOS (Apple Silicon) |

Unpack the package, copy `hazard.pak`, `visual.pak` and `music.pak` into the same folder as the program,
and start it from there. 

### Building from source

Clone the repository:

```
git clone https://github.com/EuclidVsGauss/HazardRevenge.git
cd HazardRevenge
```

#### Requirements

- **CMake ≥ 3.16**, **make** (macOS and Linux), a **C++17** compiler (Clang, GCC or MSVC) and, optionally, **Ninja**
  (used automatically when installed)
- **Python 3** (for iOS, Android and macOS .app builds), to extract the app icon from `hazard.pak`
- **SDL 3.2.0**. The desktop builds use an installed SDL3 if there is one (`find_package(SDL3)`,
  then `pkg-config sdl3`). Otherwise, and always for iOS, Android,  and the macOS app,
  CMake downloads SDL `release-3.2.0` and links it into the program.

Each platform also needs its own toolchain:

| Platform              | Needs                                                                                                                                                                                                                                                                                           |
|-----------------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| macOS                 | Xcode command line tools; optionally `brew install sdl3`                                                                                                                                                                                                                                          |
| iOS (macOS)           | Xcode with an iOS simulator runtime                                                                                                                                                                                                                                                             |
| Windows               | Visual Studio 2022 with the "Desktop development with C++" workload                                                                                                                                                                                                            |
| Linux                 | X11/Wayland/audio development headers, e.g. on Ubuntu: `libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxtst-dev libxkbcommon-dev libwayland-dev wayland-protocols libegl-dev libgl-dev libdrm-dev libgbm-dev libasound2-dev libpulse-dev libudev-dev` |
| Android (macOS/Linux) | JDK 17 or newer, an Android SDK with NDK `28.2.13676358` and CMake `4.1.2` (set `ANDROID_HOME=<sdk folder>`)                                                                                                                                                                                           |

#### Build

On macOS and Linux, open a terminal in the repository folder and run `make` with the target you want, e.g. `make macos`. 
The `ios`, `android` and `macos-app` builds bundle the assets together with the executable, so the .pak files must be copied to `assets/` before building.

| Platform              | Command                          | Result                                                                      |
|-----------------------|----------------------------------|-----------------------------------------------------------------------------|
| macOS                 | `make macos` or `make macos-app` | `build-mac/HazardRevenge` or `build-mac-app/HazardRevenge.app`                                             |
| iOS (macOS)           | `make ios`                       | `/tmp/HazardRevenge.ipa`                                                    |
| Linux                 | `make linux`                     | `build-linux/HazardRevenge`                                                 |
| Android (macOS/Linux) | `make android`                   | `android/app/build/outputs/apk/release/app-release.apk`                     |

On Windows, open a "Developer Command Prompt for VS 2022" in the repository folder and run:

```
cmake -S . -B build-win-vs -G "Visual Studio 17 2022" -A x64
cmake --build build-win-vs --config Release
```
The program is then in `build-win-vs\Release\HazardRevenge.exe`.

#### Run

##### Windows / macOS / Linux

The programs read the game data from the current folder and write saves and screenshots there.
Run them from the folder with the `.pak` files.

##### macOS app

Open `build-mac-app/HazardRevenge.app`.

##### iOS

Transfer `/tmp/HazardRevenge.ipa` to your device and install it by sideloading (e.g. AltStore or SideStore).

##### Android

`make android-install` installs and starts the APK on a phone connected over USB (with USB debugging on)
or on an emulator (`make android-emulator`, after creating the AVD once as described in the Makefile).


### Command-line flags
Run it in either fullscreen or windowed mode on Windows/macOS/Linux using any of the below flags

| Flag | Effect |
|------|--------|
| `--fullscreen`, `--full-screen` | Run in fullscreen (default) |
| `--window`, `--windowed` | Run in windowed mode |

### Patches
Edit `src/hpp/HazardPatches.hpp` and rebuild. Set the variable to 1 to enable the patch or 0 to disable the patch.  Notable variables:
- PATCH_SKIP_CD_CHECK
- PATCH_SKIP_ALL_INTROS
- PATCH_USE_KOREAN_FONT (**Note:** Requires `hazard.pak` with Korean font.)
- PATCH_FIX_UNEQUIP_BUG
- PATCH_FIX_SPECIAL_UPGRADE


## Hazard: Revenge
- [iOS demo](https://youtu.be/ybg7cjkBR6s)
- [Multiplayer version](https://github.com/EuclidVsGauss/HazardMultiplayer)
- [PakViewer](https://github.com/EuclidVsGauss/PakViewer)

## Hazard related media
### Videos
- [Intro](https://youtu.be/4L4yeFjNqNg)
- [Soundtrack](https://www.youtube.com/watch?v=_XjGS-zRusQ&list=PLJOubFP55A5h9uPkLExigmXCr4nkkMPyP)
- [Unboxing](https://m.youtube.com/watch?v=FPI3FFRBigY&pp=ygUdaGF6YXJkIGhlcm1pdCBmb3Jlc3QgdW5ib3hpbmc%3D)
- [Full playthrough](https://m.youtube.com/watch?v=i_TWclrntyU&pp=ygULSGF6YXJkIDE5OTg%3D)

### Blogs
- [Review](https://m.blog.naver.com/yesrotull/221576171873)
- [Full playthrough](https://m.blog.naver.com/nature___?noTrackingCode=true&proxyReferer=&tab=1)

### Other
- [Archived publisher website](https://web.archive.org/web/20010126072300/www.wzsoft.com/wizgame/games/hazard/index_hazard.html)
- [GOG Dreamlist](https://www.gog.com/dreamlist/game/hazard-1998)