# Cross-compile a 64-bit Windows build with MinGW-w64 (brew install mingw-w64):
#   cmake -B build_win64 -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(_triple x86_64-w64-mingw32)
set(CMAKE_C_COMPILER   ${_triple}-gcc)
set(CMAKE_CXX_COMPILER ${_triple}-g++)
set(CMAKE_RC_COMPILER  ${_triple}-windres)
# Search only the MinGW sysroot, so Homebrew's macOS SDL is not picked up.
execute_process(COMMAND ${CMAKE_CXX_COMPILER} -print-sysroot
        OUTPUT_VARIABLE _sysroot OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
set(CMAKE_FIND_ROOT_PATH ${_sysroot})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(ENV{PKG_CONFIG_LIBDIR} "${_sysroot}/lib/pkgconfig")
# Ship a self-contained exe (no libstdc++/libgcc DLLs needed next to it).
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")
