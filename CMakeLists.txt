cmake_minimum_required(VERSION 3.16)
project(HazardRevenge CXX)

# ─── iOS toolchain settings ───────────────────────────────────────────────
if(IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "iOS device architecture")
    set(CMAKE_OSX_SYSROOT "iphoneos" CACHE STRING "iOS SDK")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "Minimum iOS version")

    # Global (all targets, including SDL's): disable Xcode code signing.
    # We ad-hoc sign the final .app ourselves, then AltStore/SideStore
    # re-signs it with the user's Apple ID.
    set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
            CACHE STRING "" FORCE)
    set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "NO"
            CACHE STRING "" FORCE)
    set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO"
            CACHE STRING "" FORCE)
    set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Manual"
            CACHE STRING "" FORCE)
    set(CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM ""
            CACHE STRING "" FORCE)
endif()

# ─── Language & warnings ──────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W3 /wd4996)
else()
    add_compile_options(-Wno-format-security -Wno-deprecated-declarations
            -Wno-unknown-pragmas
            # The decompiled code assumes MSVC's signed char; ARM Linux/Android default to unsigned.
            -fsigned-char
            $<$<CXX_COMPILER_ID:Clang,AppleClang>:-fdeclspec>
            $<$<CONFIG:Debug>:-O0>
            $<$<CONFIG:Debug>:-g>
            $<$<CONFIG:Debug>:-fno-omit-frame-pointer>)
    # AddressSanitizer for desktop Debug builds (Android would need its wrap.sh setup).
    if(NOT ANDROID)
        add_compile_options($<$<CONFIG:Debug>:-fsanitize=address>)
        add_link_options($<$<CONFIG:Debug>:-fsanitize=address>)
    endif()
endif()

# ─── Backend selection ────────────────────────────────────────────────────
# Two backends:
#   * sdl (default everywhere, Windows included): the game compiles against the
#     Windows API shim in win2sdl/winshim, which runs on the SDL3 platform layer in
#     win2sdl/platform.
#   * win32 (Windows only, -DHAZARD_BACKEND=win32): native Win32 / DirectDraw /
#     DirectSound from the Windows SDK; no shim, no SDL.
set(HAZARD_BACKEND "sdl" CACHE STRING "Platform backend (sdl or win32)")
set_property(CACHE HAZARD_BACKEND PROPERTY STRINGS win32 sdl)
set(BACKEND "${HAZARD_BACKEND}")
if(NOT BACKEND MATCHES "^(win32|sdl)$")
    message(FATAL_ERROR "HAZARD_BACKEND must be win32 or sdl")
endif()
if(BACKEND STREQUAL "win32" AND NOT WIN32)
    message(FATAL_ERROR "The win32 backend needs a Windows target")
endif()
message(STATUS "Backend: ${BACKEND}")

# ─── Game data and icon (assets/) ─────────────────────────────────────────
# Builds that pack the game data (browser, iOS, macOS app; Android through Gradle) take it from
# HAZARD_ASSET_DIR, by default assets/ in the repository:
#   hazard.pak, visual.pak, music.pak    mandatory
#   hpatch.001, hpatch.002, hazard.sav   optional
#   icon-1024.png                        app icon (1024x1024 PNG), not game data
# Files are picked by name, so anything else in the folder is ignored. -DHAZARD_BUNDLE_DATA=OFF
# builds those targets without the game data (compile check, e.g. CI); the icon is still used.
# The plain desktop programs pack nothing: they read the data from the working directory.
set(HAZARD_ASSET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets" CACHE PATH "Folder with the game data and icon-1024.png")
option(HAZARD_BUNDLE_DATA "Pack the game data into the browser, iOS and macOS app builds" ON)
set(HAZARD_DATA_REQUIRED hazard.pak visual.pak music.pak)
set(HAZARD_DATA_OPTIONAL hpatch.001 hpatch.002 hazard.sav)
set(HAZARD_ICON "${HAZARD_ASSET_DIR}/icon-1024.png")

# Sets <out> to the game data files to pack (full paths); stops if a mandatory one is missing.
function(hazard_game_data out)
    set(_files "")
    if(HAZARD_BUNDLE_DATA)
        foreach(_name IN LISTS HAZARD_DATA_REQUIRED)
            if(NOT EXISTS "${HAZARD_ASSET_DIR}/${_name}")
                message(FATAL_ERROR "${HAZARD_ASSET_DIR}/${_name} not found. Put the game data in assets/, "
                        "pass -DHAZARD_ASSET_DIR=<folder>, or build without it with -DHAZARD_BUNDLE_DATA=OFF")
            endif()
            list(APPEND _files "${HAZARD_ASSET_DIR}/${_name}")
        endforeach()
        foreach(_name IN LISTS HAZARD_DATA_OPTIONAL)
            if(EXISTS "${HAZARD_ASSET_DIR}/${_name}")
                list(APPEND _files "${HAZARD_ASSET_DIR}/${_name}")
            endif()
        endforeach()
    endif()
    set(${out} "${_files}" PARENT_SCOPE)
endfunction()

# ─── macOS app bundle (make macos-app) ────────────────────────────────────
# HAZARD_MACOS_APP builds HazardRevenge.app with SDL linked statically (no Homebrew dylib), the
# game data in Contents/Resources and the icon converted to HazardRevenge.icns.
option(HAZARD_MACOS_APP "Build a self-contained macOS .app bundle" OFF)
if(HAZARD_MACOS_APP AND (NOT APPLE OR IOS))
    message(FATAL_ERROR "HAZARD_MACOS_APP is for macOS builds only")
endif()

# ─── SDL3 (only for the "sdl" backend) ────────────────────────────────────
set(SDL_PKG     "sdl3")
set(SDL_CMAKE   "SDL3")
set(SDL_GIT_TAG "release-3.2.0")

# ─── SDL discovery: find_package → pkg-config → FetchContent ─────────────
if(BACKEND STREQUAL "win32")
    message(STATUS "SDL: skipped (native Win32 backend)")

else() # BACKEND STREQUAL "sdl"
    if(NOT IOS AND NOT EMSCRIPTEN AND NOT ANDROID AND NOT HAZARD_MACOS_APP)
        find_package(${SDL_CMAKE} CONFIG QUIET)
        if(TARGET ${SDL_CMAKE}::${SDL_CMAKE})
            set(SDL_TARGET ${SDL_CMAKE}::${SDL_CMAKE})
            message(STATUS "SDL: using find_package(${SDL_CMAKE})")
        else()
            find_package(PkgConfig QUIET)
            if(PkgConfig_FOUND)
                pkg_check_modules(SDLPC QUIET IMPORTED_TARGET ${SDL_PKG})
                if(TARGET PkgConfig::SDLPC)
                    set(SDL_TARGET PkgConfig::SDLPC)
                    message(STATUS "SDL: using pkg-config ${SDL_PKG}")
                endif()
            endif()
        endif()
    else()
        message(STATUS "SDL: iOS/Android/browser target or macOS app — skipping find_package/pkg-config, using FetchContent")
    endif()

    if(NOT SDL_TARGET)
        message(STATUS "SDL: fetching ${SDL_GIT_TAG} (target: ${CMAKE_SYSTEM_NAME})")
        include(FetchContent)
        FetchContent_Declare(SDL
                GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
                GIT_TAG        ${SDL_GIT_TAG}
                GIT_SHALLOW    TRUE)
        set(SDL_TESTS    OFF CACHE BOOL "" FORCE)
        set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)

        # Static on iOS (no dylibs in the bundle), Windows (a single .exe), the browser and
        # Android (linked into libmain.so, the only native library the activity loads).
        if(IOS OR WIN32 OR EMSCRIPTEN OR ANDROID OR HAZARD_MACOS_APP)
            set(SDL_SHARED OFF CACHE BOOL "" FORCE)
            set(SDL_STATIC ON  CACHE BOOL "" FORCE)
        endif()

        FetchContent_MakeAvailable(SDL)
        set(SDL_TARGET SDL3::SDL3)
    endif()
endif()

# ─── Sources ─────────────────────────────────────────────────────────────
set(SOURCES
        src/main.cpp
        src/globals.cpp
        src/cpp/__helperLibrary/__fileHandling/AllocateFileHandleSlot.cpp
        src/cpp/__helperLibrary/__fileHandling/CloseAndResetStdHandle.cpp
        src/cpp/__helperLibrary/__fileHandling/GetCurentFilePointerLocation.cpp
        src/cpp/__helperLibrary/__fileHandling/GetIndexedFileHandle.cpp
        src/cpp/__helperLibrary/__fileHandling/MapErrorCode.cpp
        src/cpp/__helperLibrary/__fileHandling/OpenFileWithFlags.cpp
        src/cpp/__helperLibrary/__fileHandling/ReadFileFixedSize.cpp
        src/cpp/__helperLibrary/__fileHandling/ReadFileWithTranslation.cpp
        src/cpp/__helperLibrary/__fileHandling/SetFilePointer.cpp
        src/cpp/__helperLibrary/__fileHandling/SetFilePointerAndPadZeros.cpp
        src/cpp/__helperLibrary/__fileHandling/SetFileTextModeFlag.cpp
        src/cpp/__helperLibrary/__fileHandling/SetStdHandle.cpp
        src/cpp/__helperLibrary/__fileHandling/WrapperCloseFileHandle.cpp
        src/cpp/__helperLibrary/__fileHandling/WriteFileWithTranslation.cpp
        src/cpp/__helperLibrary/PseudoRng.cpp
        src/cpp/__helperLibrary/ReadInterpolatableString.cpp
        src/cpp/ConvertRGBPaletteTo16Bit.cpp
        src/cpp/CoreActClass/ClearCoreActClass.cpp
        src/cpp/CoreGameLoop.cpp
        src/cpp/Create16BitImageFromPalette.cpp
        src/cpp/DecodeShadowSprite.cpp
        src/cpp/DecodeSolidSprite.cpp
        src/cpp/GetTickCountsAndAsyncStates.cpp
        src/cpp/InitializeMusicObject.cpp
        src/cpp/InitializeSfxObject.cpp
        src/cpp/__helperLibrary/IsGreaterThanFloat.cpp
        src/cpp/LoadFileFromArchive.cpp
        src/cpp/MainFunction.cpp
        src/cpp/Maximum.cpp
        src/cpp/Minimum.cpp
        src/cpp/ParseBmpFile.cpp
        src/cpp/PixelCalculations_DirectDrawSurface.cpp
        src/cpp/ProcessPakFile.cpp
        src/cpp/ReleaseDirectDraw.cpp
        src/cpp/ResetRngAndAsyncKeys.cpp
        src/cpp/RunMenuSound.cpp
        src/cpp/SaveScreenshot.cpp
        src/cpp/SetRngSeed.cpp
        src/cpp/ShutDownMusicObject.cpp
        src/cpp/ShutDownSfxObject.cpp
        src/cpp/TalkboxTextFontRelated.cpp
        src/cpp/TrackObjects.cpp
        src/cpp/ValidateDirectXInstallation.cpp
        src/cpp/WrapperMessageBoxA.cpp
)

file(GLOB SOURCES_CLASSES
        "src/cpp/_Animations/AnimationSpell/*.cpp"
        "src/cpp/_Animations/AnimationStatusSpell/*.cpp"
        "src/cpp/_Animations/AnimationSummon/*.cpp"
        "src/cpp/_GameWindows/GameOverWindow/*.cpp"
        "src/cpp/_GameWindows/GameWindow/*.cpp"
        "src/cpp/_GameWindows/GameWindowBase/*.cpp"
        "src/cpp/_GameWindows/GameWindowBuy/*.cpp"
        "src/cpp/_GameWindows/GameWindowCharacter/*.cpp"
        "src/cpp/_GameWindows/GameWindowDialogue/*.cpp"
        "src/cpp/_GameWindows/GameWindowInventory/*.cpp"
        "src/cpp/_GameWindows/GameWindowMenu/*.cpp"
        "src/cpp/_GameWindows/GameWindowMerchant/*.cpp"
        "src/cpp/_GameWindows/GameWindowRegroup/*.cpp"
        "src/cpp/_GameWindows/GameWindowSave/*.cpp"
        "src/cpp/_GameWindows/GameWindowSell/*.cpp"
        "src/cpp/_GameWindows/GameWindowSidebar/*.cpp"
        "src/cpp/_GameWindows/GameWindowSpellcast/*.cpp"
        "src/cpp/_GameWindows/GameWindowWeapon/*.cpp"
        "src/cpp/_RunTickClasses/CoreGameClass/*.cpp"
        "src/cpp/_RunTickClasses/CoreLoadSavedGames/*.cpp"
        "src/cpp/_RunTickClasses/CoreMovieClass/*.cpp"
        "src/cpp/_RunTickClasses/CoreStartMenu/*.cpp"
        "src/cpp/_Scene/SceneInstance/*.cpp"
        "src/cpp/_Scene/EventHandler/*.cpp"
        "src/cpp/_Scene/GridHandler/*.cpp"
        "src/cpp/_Scene/SceneHandler/*.cpp"
        "src/cpp/_SceneClasses/SceneClassAniBg/*.cpp"
        "src/cpp/_SceneClasses/SceneClassAniBg_2/*.cpp"
        "src/cpp/_SceneClasses/SceneClassBoss/*.cpp"
        "src/cpp/_SceneClasses/SceneClassBox/*.cpp"
        "src/cpp/_SceneClasses/SceneClassButton/*.cpp"
        "src/cpp/_SceneClasses/SceneClassCamera/*.cpp"
        "src/cpp/_SceneClasses/SceneClassCameraBase/*.cpp"
        "src/cpp/_SceneClasses/SceneClassCloud/*.cpp"
        "src/cpp/_SceneClasses/SceneClassCommand/*.cpp"
        "src/cpp/_SceneClasses/SceneClassDoor/*.cpp"
        "src/cpp/_SceneClasses/SceneClassGate/*.cpp"
        "src/cpp/_SceneClasses/SceneClassGate0/*.cpp"
        "src/cpp/_SceneClasses/SceneClassItem/*.cpp"
        "src/cpp/_SceneClasses/SceneClassMap/*.cpp"
        "src/cpp/_SceneClasses/SceneClassMoveTile/*.cpp"
        "src/cpp/_SceneClasses/SceneClassNoise/*.cpp"
        "src/cpp/_SceneClasses/SceneClassRect/*.cpp"
        "src/cpp/_SceneClasses/SceneClassSwitch/*.cpp"
        "src/cpp/_SceneClasses/SceneClassUser/*.cpp"
        "src/cpp/_Sound/MusicObject/*.cpp"
        "src/cpp/_Sound/SfxObject/*.cpp"
        "src/cpp/_Sound/SfxObjectBase/*.cpp"
        "src/cpp/_Unpack/UnpackedFile32/*.cpp"
        "src/cpp/_Unpack/UnpackedFile44/*.cpp"
        "src/cpp/_Unpack/UnpackedFile8248/*.cpp"
        "src/cpp/_Unpack/UnpackedFileBase/*.cpp"
        "src/cpp/_Unpack/UnpackedFileTiny/*.cpp"
        "src/cpp/BloodObject/*.cpp"
        "src/cpp/CoreActClass/*.cpp"
        "src/cpp/PathfindingState/*.cpp"
        "src/cpp/TmpPaddedObjects/*.cpp"
        "src/cpp/TmpTileLayout/*.cpp"
)

# Header files for dependency tracking
file(GLOB_RECURSE HEADERS
        "src/hpp/*.hpp"
)

# ─── Backend-specific sources ─────────────────────────────────────────────
if(BACKEND STREQUAL "win32")
    list(APPEND SOURCES src/cpp/__callback/GameLoopCallback.cpp)

elseif(BACKEND STREQUAL "sdl")
    # The original window procedure; the shim does not dispatch messages to it (yet).
    list(APPEND SOURCES src/cpp/__callback/GameLoopCallback.cpp)

    # SDL3 platform layer: the only code that sees SDL's headers (and, on Windows, the
    # real <windows.h> that SDL includes). Never put win2sdl/winshim on its include path.
    # OBJECT, not STATIC: main() lives here, and MinGW would otherwise take its own
    # fallback main (which calls WinMain) instead of pulling ours out of an archive.
    add_library(hazard_platform OBJECT
            win2sdl/platform/platform_sdl3.cpp
            win2sdl/platform/platform_main.cpp)
    target_include_directories(hazard_platform PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/win2sdl/platform)
    target_link_libraries(hazard_platform PRIVATE ${SDL_TARGET})
    set_target_properties(hazard_platform PROPERTIES CXX_STANDARD 17)

    # Windows API shim for the game code, built only on platform.h (no SDL headers).
    add_library(hazard_winshim STATIC
            win2sdl/winshim/windows.cpp
            win2sdl/winshim/ddraw.cpp
            win2sdl/winshim/dsound.cpp)
    target_include_directories(hazard_winshim PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/win2sdl/winshim
            ${CMAKE_CURRENT_SOURCE_DIR}/win2sdl/platform)
endif()

# ─── Target ───────────────────────────────────────────────────────────────
if(ANDROID)
    # SDL's Java activity loads libmain.so and calls SDL_main (main() renamed by SDL_main.h);
    # built by Gradle from android/app/build.gradle.
    add_library(HazardRevenge SHARED ${SOURCES} ${SOURCES_CLASSES} ${HEADERS})
    set_target_properties(HazardRevenge PROPERTIES OUTPUT_NAME main)
else()
    add_executable(HazardRevenge ${SOURCES} ${SOURCES_CLASSES} ${HEADERS})
endif()

# ─── Include directories ──────────────────────────────────────────────────
target_include_directories(HazardRevenge PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/hpp)

# HAZARD_SDL selects the shim code paths (see src/hpp/HazardPlatform.hpp).
if(BACKEND STREQUAL "sdl")
    target_compile_definitions(HazardRevenge PRIVATE HAZARD_SDL)
endif()

# The shim's headers (windows.h, ddraw.h, dsound.h) come from hazard_winshim's
# include path, so they shadow the system ones for game code on every platform.
# ─── Link libraries ───────────────────────────────────────────────────────
if(BACKEND STREQUAL "sdl")
    target_link_libraries(HazardRevenge PRIVATE hazard_winshim hazard_platform)
endif()

if(BACKEND STREQUAL "win32")
    target_link_libraries(HazardRevenge PRIVATE
            ddraw
            dsound
            winmm
            user32
            gdi32)
endif()

# ─── Browser (Emscripten) ─────────────────────────────────────────────────
#   source ~/opt/emsdk/emsdk_env.sh
#   emcmake cmake -B build_web -G Ninja -DCMAKE_BUILD_TYPE=Release && ninja -C build_web
#   then serve build_web over HTTP (e.g. python3 -m http.server -d build_web) and open HazardRevenge.html.
if(EMSCRIPTEN)
    set_target_properties(HazardRevenge PROPERTIES SUFFIX ".html")
    target_link_options(HazardRevenge PRIVATE
            # The game blocks in its own loop; ASYNCIFY lets Sleep and each presented frame
            # return to the browser and resume (see plat_sleep_ms / plat_present).
            -sASYNCIFY
            -sASYNCIFY_STACK_SIZE=1048576
            -sSTACK_SIZE=8MB
            -sALLOW_MEMORY_GROWTH=1
            -sFORCE_FILESYSTEM=1)

    # First version: the game data is packed into HazardRevenge.data and downloaded before start
    # (~375 MB). On-demand loading is a later step (notes/sdl3_port_plan.md, browser specifics).
    hazard_game_data(_data)
    foreach(_file IN LISTS _data)
        get_filename_component(_name "${_file}" NAME)
        target_link_options(HazardRevenge PRIVATE "SHELL:--preload-file ${_file}@/${_name}")
        set_property(TARGET HazardRevenge APPEND PROPERTY LINK_DEPENDS "${_file}")
    endforeach()
endif()

# ─── macOS app bundle ─────────────────────────────────────────────────────
if(HAZARD_MACOS_APP)
    set_target_properties(HazardRevenge PROPERTIES
            MACOSX_BUNDLE TRUE
            MACOSX_BUNDLE_BUNDLE_NAME "Hazard"
            MACOSX_BUNDLE_GUI_IDENTIFIER "com.yourname.hazardrevenge"
            MACOSX_BUNDLE_BUNDLE_VERSION "1.0"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0")
    hazard_game_data(_data)
    foreach(_file IN LISTS _data)
        target_sources(HazardRevenge PRIVATE "${_file}")
        set_source_files_properties("${_file}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    endforeach()
    if(EXISTS "${HAZARD_ICON}")
        set(_icns "${CMAKE_BINARY_DIR}/HazardRevenge.icns")
        add_custom_command(OUTPUT "${_icns}"
                COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/cmake/make-icns.sh" "${HAZARD_ICON}" "${_icns}"
                DEPENDS "${HAZARD_ICON}" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/make-icns.sh"
                COMMENT "Converting icon-1024.png to HazardRevenge.icns")
        target_sources(HazardRevenge PRIVATE "${_icns}")
        set_source_files_properties("${_icns}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
        set_target_properties(HazardRevenge PROPERTIES MACOSX_BUNDLE_ICON_FILE HazardRevenge.icns)
    endif()
endif()

# ─── iOS bundle metadata ──────────────────────────────────────────────────
if(IOS)
    set_target_properties(HazardRevenge PROPERTIES
            MACOSX_BUNDLE TRUE
            MACOSX_BUNDLE_BUNDLE_NAME "HazardRevenge"
            MACOSX_BUNDLE_GUI_IDENTIFIER "com.yourname.hazardrevenge"
            MACOSX_BUNDLE_BUNDLE_VERSION "1.0"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0")
endif()

if(IOS)
    # The game data from assets/ goes into the bundle (InitPakPaths reads it from there, and
    # copies hazard.sav to the app's data folder on first start).
    hazard_game_data(_data)
    if(HAZARD_BUNDLE_DATA AND NOT EXISTS "${HAZARD_ASSET_DIR}/hazard.sav")
        # No save file supplied: bundle an empty one (316176 zero bytes), as the iOS build always has.
        set(_emptySave "${CMAKE_BINARY_DIR}/empty-save/hazard.sav")
        if(NOT EXISTS "${_emptySave}")
            file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/empty-save")
            execute_process(COMMAND dd if=/dev/zero "of=${_emptySave}" bs=316176 count=1
                    OUTPUT_QUIET ERROR_QUIET)
        endif()
        list(APPEND _data "${_emptySave}")
    endif()
    foreach(_file IN LISTS _data)
        target_sources(HazardRevenge PRIVATE "${_file}")
        set_source_files_properties("${_file}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    endforeach()
endif()

if(IOS)
    set_target_properties(HazardRevenge PROPERTIES
            XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon"
    )
endif()

if(IOS)
    # ios/Assets.xcassets supplies the catalog layout; its AppIcon image is replaced by
    # assets/icon-1024.png when that exists (configure_file re-runs CMake when the icon changes).
    set(ASSET_CATALOG "${CMAKE_BINARY_DIR}/Assets.xcassets")
    file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/ios/Assets.xcassets/" DESTINATION "${ASSET_CATALOG}")
    if(EXISTS "${HAZARD_ICON}")
        configure_file("${HAZARD_ICON}" "${ASSET_CATALOG}/AppIcon.appiconset/icon-1024.png" COPYONLY)
    endif()
    target_sources(HazardRevenge PRIVATE "${ASSET_CATALOG}")
    set_source_files_properties("${ASSET_CATALOG}"
            PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
endif()

if(IOS)
    set_target_properties(HazardRevenge PROPERTIES
            MACOSX_BUNDLE_INFO_PLIST
            "${CMAKE_CURRENT_SOURCE_DIR}/ios/Info.plist.in")
endif()

# ─── Output layout ────────────────────────────────────────────────────────
set_target_properties(HazardRevenge PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
