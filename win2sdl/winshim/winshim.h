#ifndef WINSHIM_INTERNAL_H
#define WINSHIM_INTERNAL_H

// State shared by the shim's own source files (windows.cpp, ddraw.cpp, dsound.cpp).
// Not for game code.

#include "platform.h"
#include "windows.h"

extern bool ARGV_PLAY_IN_FULLSCREEN;
extern LPCSTR _lpClassName;
extern LPCSTR _lpWindowName;
extern DWORD g_lastError;

const int logicalWidth = 640;
const int logicalHeight = 480;

// Initialises the platform layer and the shim's own state (idempotent).
void WinShimInit();
void WinShimShutdown();

PlatWindow* WinShimWindow(HWND hwnd);
HWND WinShimFirstWindow();

// Registers the DirectSound mixer with the platform's audio device (dsound.cpp).
void WinShimDSoundInit();

#endif
