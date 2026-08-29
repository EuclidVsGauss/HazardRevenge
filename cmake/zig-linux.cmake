# Cross-compile for Linux with zig (https://ziglang.org) as the C/C++ toolchain:
#   cmake -B build_linux -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/zig-linux.cmake
#   cmake -B build_linux_arm64 -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/zig-linux.cmake -DZIG_TARGET=aarch64-linux-gnu.2.31
#
# zig ships glibc/libc++ for every target, but no X11/Wayland/ALSA/PulseAudio headers. SDL3 built this
# way therefore only has its dummy/offscreen video and audio drivers: the build proves that the game,
# the shim and the platform layer compile and link for Linux. For a playable Linux binary, build on
# Linux (or point CMAKE_SYSROOT at a distribution sysroot with those -dev packages).

set(CMAKE_SYSTEM_NAME Linux)

if(NOT ZIG_TARGET)
    set(ZIG_TARGET "x86_64-linux-gnu.2.31")
endif()
if(ZIG_TARGET MATCHES "^aarch64")
    set(CMAKE_SYSTEM_PROCESSOR aarch64)
else()
    set(CMAKE_SYSTEM_PROCESSOR x86_64)
endif()
# Pass the choice on to try_compile() projects, which re-read this file.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES ZIG_TARGET)

find_program(ZIG_EXECUTABLE zig REQUIRED)

# CMake needs one executable per tool, so generate small wrappers around `zig cc` etc.
set(_wrappers "${CMAKE_BINARY_DIR}/zig-wrappers")
file(MAKE_DIRECTORY "${_wrappers}")
foreach(_tool cc c++ ar ranlib)
    if(_tool STREQUAL "cc" OR _tool STREQUAL "c++")
        set(_cmd "exec \"${ZIG_EXECUTABLE}\" ${_tool} -target ${ZIG_TARGET} \"$@\"")
    else()
        set(_cmd "exec \"${ZIG_EXECUTABLE}\" ${_tool} \"$@\"")
    endif()
    file(WRITE "${_wrappers}/zig-${_tool}" "#!/bin/sh\n${_cmd}\n")
    file(CHMOD "${_wrappers}/zig-${_tool}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE)
endforeach()

set(CMAKE_C_COMPILER   "${_wrappers}/zig-cc")
set(CMAKE_CXX_COMPILER "${_wrappers}/zig-c++")
set(CMAKE_AR           "${_wrappers}/zig-ar" CACHE FILEPATH "" FORCE)
set(CMAKE_RANLIB       "${_wrappers}/zig-ranlib" CACHE FILEPATH "" FORCE)

# No X11/Wayland headers here: let SDL build anyway (dummy/offscreen video only, see above).
set(SDL_UNIX_CONSOLE_BUILD ON CACHE BOOL "Build SDL without X11/Wayland (zig cross-build)" FORCE)

# Never pick up the host's (macOS/Homebrew) SDL or pkg-config files.
set(CMAKE_FIND_ROOT_PATH "${CMAKE_BINARY_DIR}/no-host-packages")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(ENV{PKG_CONFIG_LIBDIR} "${CMAKE_BINARY_DIR}/no-host-packages")
