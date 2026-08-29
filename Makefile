# Makefile for building HazardRevenge across platforms (all builds go through CMakeLists.txt).
# The MSVC6 byte-matching build is separate (build.msvc6.ninja) and not covered here.

APP_NAME := HazardRevenge

# ---------- Build settings ----------
BUILD_TYPE ?= Release
# Ninja when available (faster rebuilds), otherwise CMake's default generator.
GENERATOR  ?= $(if $(shell command -v ninja 2>/dev/null),Ninja,)
GEN_FLAG   := $(if $(GENERATOR),-G "$(GENERATOR)",)
CMAKE_BUILD := cmake --build
# Extra configure options, e.g. CMAKE_ARGS="-DSDL_SHARED=OFF -DSDL_STATIC=ON" (used by CI).
CMAKE_ARGS ?=
# Extra Gradle options for make android, e.g. GRADLE_ARGS=-PhazardNoAssets (APK without the paks).
GRADLE_ARGS ?=

# Toolchain locations (override on the command line, e.g. make web EMSDK=/path/to/emsdk)
EMSDK ?= $(HOME)/opt/emsdk
WEB_PORT ?= 8000
# The SDK: $ANDROID_HOME if set, else ~/opt/android-sdk, else Android Studio's default location.
ANDROID_HOME ?= $(firstword $(wildcard $(HOME)/opt/android-sdk $(HOME)/Library/Android/sdk) $(HOME)/opt/android-sdk)
ADB := "$(ANDROID_HOME)/platform-tools/adb"
ANDROID_AVD ?= hazard35
ANDROID_JAVA_HOME ?= $(shell /usr/libexec/java_home -v 21 2>/dev/null)
ANDROID_APK := android/app/build/outputs/apk/release/app-release.apk
ANDROID_PACKAGE := com.yourname.hazardrevenge

# ---------- Build directories ----------
IOS_BUILD_DIR         := build-ios
MAC_BUILD_DIR         := build-mac
MAC_APP_BUILD_DIR     := build-mac-app
WIN_BUILD_DIR         := build-win
WIN32_BUILD_DIR       := build-win-native
WIN_VS_BUILD_DIR      := build-win-vs
LINUX_BUILD_DIR       := build-linux
LINUX_X64_BUILD_DIR   := build-linux-x64
LINUX_ARM64_BUILD_DIR := build-linux-arm64
WEB_BUILD_DIR         := build-web

IOS_CONFIG := Release
IOS_APP    := $(IOS_BUILD_DIR)/$(IOS_CONFIG)/$(APP_NAME).app
IOS_IPA    := /tmp/$(APP_NAME).ipa

# ---------- Game data and icon ----------
# All builds that pack data take it from ASSETS (default assets/):
#   hazard.pak, visual.pak, music.pak (mandatory), hpatch.001, hpatch.002, hazard.sav (optional),
#   icon-1024.png (app icon). PAKS=<folder> is accepted as an older name for ASSETS.
ASSETS ?= $(if $(PAKS),$(PAKS),assets)
ASSETS_DIR := $(abspath $(ASSETS))
REQUIRED_DATA := hazard.pak visual.pak music.pak
# App icon for Android, iOS and the macOS app: your own icon-1024.png in ASSETS, or else extracted
# from hazard.exe inside hazard.pak by tools/extract_icon.py (make icon).
ICON := $(ASSETS_DIR)/icon-1024.png
PYTHON ?= python3

.DEFAULT_GOAL := help

.PHONY: help all ios macos macos-app run-macos run-linux check-data icon windows windows-native windows-vs linux linux-x64 linux-arm64 web web-serve \
        android android-emulator android-install android-log clean-android \
        ios-configure ios-build ios-sign ios-package ios-check-assets \
        configure build sign package \
        clean clean-ios clean-macos clean-windows clean-linux clean-web

# ---------- Help (default target) ----------
help:
	@echo "Available targets (BUILD_TYPE=$(BUILD_TYPE), generator: $(if $(GENERATOR),$(GENERATOR),cmake default)):"
	@echo "  macos           macOS, SDL3                                  -> $(MAC_BUILD_DIR)/"
	@echo "  macos-app       macOS HazardRevenge.app with the game data and icon inside"
	@echo "                  -> $(MAC_APP_BUILD_DIR)/$(APP_NAME).app (saves go to ~/Library/Application Support/yourorg/hazardrevenge)"
	@echo "  run-macos       Run the macos build inside $(ASSETS)/ (saves go there); run-linux likewise"
	@echo "  icon            Extract the game's icon from hazard.pak to $(ASSETS)/icon-1024.png if it is missing"
	@echo "                  (done automatically by macos-app, ios and android)"
	@echo "  ios             iOS .ipa (configure/build/sign/package)      -> $(IOS_IPA)"
	@echo "  windows         Windows x64, SDL3, cross-compiled with MinGW -> $(WIN_BUILD_DIR)/$(APP_NAME).exe"
	@echo "  windows-native  Windows x64, native DirectDraw/DirectSound (MinGW)"
	@echo "                  (does not run under Wine/CrossOver on macOS: no 16-bit display modes)"
	@echo "  windows-vs      Windows x64 with Visual Studio 2022 (run on Windows)"
	@echo "  linux           Linux, built on Linux itself (real X11/Wayland/audio)"
	@echo "  linux-x64       Linux x86_64 cross-build with zig  (build check only:"
	@echo "  linux-arm64     Linux arm64 cross-build with zig    SDL has dummy video/audio)"
	@echo "  web             Browser build with Emscripten ($(EMSDK))  -> $(WEB_BUILD_DIR)/"
	@echo "  web-serve       Serve $(WEB_BUILD_DIR) on http://localhost:$(WEB_PORT)/$(APP_NAME).html"
	@echo "  android         Android APK (arm64, Gradle + NDK in $(ANDROID_HOME)) -> $(ANDROID_APK)"
	@echo "  android-emulator Start the Android emulator (AVD $(ANDROID_AVD)) in the background"
	@echo "  android-install Install and start the APK on a USB-connected device or emulator (adb);"
	@echo "                  waits until the device has finished booting"
	@echo "  android-log     Show the game's files/debug.log from the device"
	@echo "  all             macos windows linux-x64 linux-arm64 web android (the ones that build on macOS)"
	@echo "  clean           Remove all build directories"
	@echo "                  (per platform: clean-ios, clean-macos, clean-windows, clean-linux, clean-web, clean-android)"
	@echo "  help            Show this message (default)"
	@echo "Game data: $(ASSETS)/ (hazard.pak, visual.pak, music.pak; optional hpatch.001, hpatch.002, hazard.sav;"
	@echo "           icon-1024.png). ASSETS=<folder> uses another folder."
	@echo "Options: BUILD_TYPE=Debug (ASan), GENERATOR=\"Unix Makefiles\", EMSDK=..., WEB_PORT=...,"
	@echo "         ANDROID_HOME=..., ANDROID_JAVA_HOME=... (JDK 17 or newer), ANDROID_AVD=..."

all: macos windows linux-x64 linux-arm64 web android

# ================= iOS =================
ios: ios-package

# The mandatory game data must be in ASSETS (CMake and Gradle check it again).
# The icon is only created when missing, so an icon-1024.png you supply is never replaced.
# Without hazard.pak (e.g. CI) the builds go on without the game's icon.
icon:
	@if [ -f "$(ICON)" ]; then \
		echo "Icon: $(ICON)"; \
	elif [ -f "$(ASSETS_DIR)/hazard.pak" ]; then \
		$(PYTHON) tools/extract_icon.py --pak "$(ASSETS_DIR)/hazard.pak" -o "$(ICON)"; \
	else \
		echo "Icon: no $(ICON) and no hazard.pak to extract it from; building without the game's icon"; \
	fi

check-data:
	@for f in $(REQUIRED_DATA); do \
		if [ ! -f "$(ASSETS_DIR)/$$f" ]; then echo "Error: $(ASSETS_DIR)/$$f is missing." >&2; exit 1; fi; \
	done

# Kept for older scripts; the data now comes from ASSETS (CMake bundles an empty hazard.sav if none is there).
ios-check-assets: check-data

ios-configure: check-data icon
	cmake -S . -B $(IOS_BUILD_DIR) -G Xcode -DHAZARD_ASSET_DIR="$(ASSETS_DIR)" $(CMAKE_ARGS) \
		-DCMAKE_SYSTEM_NAME=iOS \
		-DCMAKE_OSX_ARCHITECTURES=arm64 \
		-DCMAKE_OSX_SYSROOT=iphoneos \
		-DCMAKE_OSX_DEPLOYMENT_TARGET=15.0

ios-build: ios-configure
	$(CMAKE_BUILD) $(IOS_BUILD_DIR) --config $(IOS_CONFIG)

ios-sign: ios-build
	codesign --force --sign - --generate-entitlement-der "$(IOS_APP)"

ios-package: ios-sign
	@STAGE=$$(mktemp -d) && \
		mkdir -p "$$STAGE/Payload" && \
		ditto "$(IOS_APP)" "$$STAGE/Payload/$(APP_NAME).app" && \
		( cd "$$STAGE" && zip -qry $(IOS_IPA) Payload ) && \
		rm -rf "$$STAGE" && \
		echo "Built $(IOS_IPA)"

# Backwards-compatible aliases for the old iOS-only targets
configure: ios-configure
build:     ios-build
sign:      ios-sign
package:   ios-package

# ================= macOS =================
macos:
	cmake -S . -B $(MAC_BUILD_DIR) $(GEN_FLAG) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) $(CMAKE_ARGS)
	$(CMAKE_BUILD) $(MAC_BUILD_DIR) --parallel

# Run the plain desktop builds inside the data folder: they read the data, and write saves and
# screenshots, in the working directory.
run-macos: check-data
	cd "$(ASSETS_DIR)" && "$(CURDIR)/$(MAC_BUILD_DIR)/$(APP_NAME)" $(ARGS)

run-linux: check-data
	cd "$(ASSETS_DIR)" && "$(CURDIR)/$(LINUX_BUILD_DIR)/$(APP_NAME)" $(ARGS)

# Self-contained app bundle: SDL linked statically, the game data from ASSETS in Contents/Resources,
# icon-1024.png as the app icon. At startup the app links the data into
# ~/Library/Application Support/yourorg/hazardrevenge and runs from there, so saves, screenshots
# and debug.log stay outside the (read-only) bundle.
macos-app: check-data icon
	cmake -S . -B $(MAC_APP_BUILD_DIR) $(GEN_FLAG) -DCMAKE_BUILD_TYPE=Release $(CMAKE_ARGS) \
		-DHAZARD_MACOS_APP=ON -DHAZARD_ASSET_DIR="$(ASSETS_DIR)"
	@# Start from an empty bundle, so files no longer in ASSETS (e.g. an old hazard.sav) don't linger.
	rm -rf "$(MAC_APP_BUILD_DIR)/$(APP_NAME).app"
	$(CMAKE_BUILD) $(MAC_APP_BUILD_DIR) --parallel
	codesign --force --sign - "$(MAC_APP_BUILD_DIR)/$(APP_NAME).app"
	@echo "Built $(MAC_APP_BUILD_DIR)/$(APP_NAME).app"

# ================= Windows =================
# Cross-compiled from macOS/Linux with MinGW-w64 (brew install mingw-w64): one static .exe.
windows:
	cmake -S . -B $(WIN_BUILD_DIR) $(GEN_FLAG) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) $(CMAKE_ARGS) \
		-DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake
	$(CMAKE_BUILD) $(WIN_BUILD_DIR) --parallel

windows-native:
	cmake -S . -B $(WIN32_BUILD_DIR) $(GEN_FLAG) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) $(CMAKE_ARGS) \
		-DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake -DHAZARD_BACKEND=win32
	$(CMAKE_BUILD) $(WIN32_BUILD_DIR) --parallel

# On Windows with Visual Studio 2022 (SDL3 backend; add -DHAZARD_BACKEND=win32 for the native one).
windows-vs:
	cmake -S . -B $(WIN_VS_BUILD_DIR) -G "Visual Studio 17 2022" -A x64
	$(CMAKE_BUILD) $(WIN_VS_BUILD_DIR) --config $(BUILD_TYPE)

# ================= Linux =================
# Native build on Linux; SDL3 comes from the distribution or is fetched and built with the
# X11/Wayland/ALSA/PulseAudio -dev packages that are installed.
linux:
	cmake -S . -B $(LINUX_BUILD_DIR) $(GEN_FLAG) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) $(CMAKE_ARGS)
	$(CMAKE_BUILD) $(LINUX_BUILD_DIR) --parallel

# Cross-builds with zig (https://ziglang.org, `zig` on PATH); see cmake/zig-linux.cmake.
linux-x64:
	cmake -S . -B $(LINUX_X64_BUILD_DIR) $(GEN_FLAG) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) $(CMAKE_ARGS) \
		-DCMAKE_TOOLCHAIN_FILE=cmake/zig-linux.cmake -DZIG_TARGET=x86_64-linux-gnu.2.31
	$(CMAKE_BUILD) $(LINUX_X64_BUILD_DIR) --parallel

linux-arm64:
	cmake -S . -B $(LINUX_ARM64_BUILD_DIR) $(GEN_FLAG) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) $(CMAKE_ARGS) \
		-DCMAKE_TOOLCHAIN_FILE=cmake/zig-linux.cmake -DZIG_TARGET=aarch64-linux-gnu.2.31
	$(CMAKE_BUILD) $(LINUX_ARM64_BUILD_DIR) --parallel

# ================= Browser =================
# Emscripten: uses emcmake from PATH, or sources $(EMSDK)/emsdk_env.sh. The game data from ASSETS is preloaded
# into $(WEB_BUILD_DIR)/$(APP_NAME).data (~375 MB).
web:
	@if ! command -v emcmake >/dev/null 2>&1; then \
		if [ ! -f "$(EMSDK)/emsdk_env.sh" ]; then \
			echo "Error: emcmake not on PATH and no $(EMSDK)/emsdk_env.sh (set EMSDK=...)" >&2; \
			exit 1; \
		fi; \
		. "$(EMSDK)/emsdk_env.sh" >/dev/null 2>&1; \
	fi; \
	emcmake cmake -S . -B $(WEB_BUILD_DIR) $(GEN_FLAG) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) -DHAZARD_ASSET_DIR="$(ASSETS_DIR)" $(CMAKE_ARGS) && \
	$(CMAKE_BUILD) $(WEB_BUILD_DIR) --parallel

web-serve:
	@echo "Open http://localhost:$(WEB_PORT)/$(APP_NAME).html"
	python3 -m http.server $(WEB_PORT) -d $(WEB_BUILD_DIR)

# ================= Android =================
# Gradle project in android/ (SDL 3.2.0's activity); it runs this CMakeLists.txt for libmain.so and
# packs the paks from the repository root into the APK. The APK is signed with the local debug key.
android: icon
	cd android && JAVA_HOME="$(ANDROID_JAVA_HOME)" ANDROID_HOME="$(ANDROID_HOME)" ./gradlew assembleRelease -PhazardDataDir="$(ASSETS_DIR)" $(GRADLE_ARGS)
	@echo "Built $(ANDROID_APK)"

# Create the AVD once per user account:
#   $(ANDROID_HOME)/cmdline-tools/latest/bin/avdmanager create avd -n hazard35 \
#       -k "system-images;android-35;default;arm64-v8a" -d pixel_6
android-emulator:
	"$(ANDROID_HOME)/emulator/emulator" -avd $(ANDROID_AVD) -no-metrics -no-boot-anim > /dev/null 2>&1 &
	@echo "Emulator starting; make android-install waits for it to finish booting"

android-install:
	@echo "Waiting for the device to finish booting..."
	@$(ADB) wait-for-device
	@until [ "$$($(ADB) shell getprop sys.boot_completed 2>/dev/null | tr -d '\r')" = 1 ]; do sleep 2; done
	$(ADB) install -r "$(ANDROID_APK)"
	$(ADB) shell am start -n $(ANDROID_PACKAGE)/.HazardActivity

android-log:
	$(ADB) shell run-as $(ANDROID_PACKAGE) cat files/debug.log

# ================= Cleanup =================
clean-ios:
	rm -rf $(IOS_BUILD_DIR) $(IOS_IPA)

clean-macos:
	rm -rf $(MAC_BUILD_DIR) $(MAC_APP_BUILD_DIR)

clean-windows:
	rm -rf $(WIN_BUILD_DIR) $(WIN32_BUILD_DIR) $(WIN_VS_BUILD_DIR)

clean-linux:
	rm -rf $(LINUX_BUILD_DIR) $(LINUX_X64_BUILD_DIR) $(LINUX_ARM64_BUILD_DIR)

clean-web:
	rm -rf $(WEB_BUILD_DIR)

clean-android:
	rm -rf android/.gradle android/build android/app/build android/app/.cxx

clean: clean-ios clean-macos clean-windows clean-linux clean-web clean-android
