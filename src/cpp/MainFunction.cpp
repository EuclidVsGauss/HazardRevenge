#include <stdio.h>
#include <windows.h>
#include "HazardGlobals.hpp"
#include "HazardPatches.hpp"
#ifndef _MSC_VER
#include <string>
#include <SDL3/SDL.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_platform.h>
#endif

const byte VirtualKey_C = 0x43;
const byte VirtualKey_F = 0x46;
const byte VirtualKey_K = 0x4b;
const byte VirtualKey_U = 0x55;

#if defined(SDL_PLATFORM_IOS) || defined(__IPHONEOS__)
static void CopyFileIfMissing(const char* source, const char* destination) {
  FILE* existing = fopen(destination, "rb");
  if (existing != nullptr) {
    fclose(existing);
    return;
  }
  FILE* in = fopen(source, "rb");
  if (in == nullptr) {
    return;
  }
  FILE* out = fopen(destination, "wb");
  if (out == nullptr) {
    fclose(in);
    return;
  }
  char buffer[8192];
  size_t bytesRead;
  while ((bytesRead = fread(buffer, 1, sizeof(buffer), in)) > 0) {
    fwrite(buffer, 1, bytesRead, out);
  }
  fclose(in);
  fclose(out);
}

void InitPakPaths() {
  const char* base = SDL_GetBasePath();
  if (!base) {
    fprintf(stderr, "SDL_GetBasePath failed: %s\n", SDL_GetError());
    return;
  }
  std::snprintf(s_music_pak, sizeof(s_music_pak), "%smusic.pak", base);
  std::snprintf(s_hazard_pak, sizeof(s_hazard_pak), "%shazard.pak", base);
  std::snprintf(s_visual_pak, sizeof(s_visual_pak), "%svisual.pak", base);

  std::snprintf(s_hpatch_001, sizeof(s_hpatch_001), "%shpatch.001", base);
  std::snprintf(s_hpatch_002, sizeof(s_hpatch_002), "%shpatch.002", base);

#if PATCH_IOS_HIDE_SAVE_FILE
  char* pref = SDL_GetPrefPath("yourorg", "hazardrevenge");
#else
  const char* pref = SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS);
#endif
  if (pref != nullptr) {
    std::snprintf(s_hazard_sav, sizeof(s_hazard_sav),
                  "%shazard.sav", pref);
    std::string bundledSave = std::string(base) + "hazard.sav";
    CopyFileIfMissing(bundledSave.c_str(), s_hazard_sav);
#if PATCH_IOS_HIDE_SAVE_FILE
    SDL_free(pref);
#endif
  }
  else {
    std::snprintf(s_hazard_sav, sizeof(s_hazard_sav),
                  "%shazard.sav", base);
  }
}
#endif

UINT WINAPI MainFunction(HINSTANCE param_1, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd) {
#if PATCH_SKIP_CD_CHECK == 0
  char driveRoot[4] = "c:\\";
#endif
  ATOM registerClassResult;
  WNDCLASSA windowClass;
  tagMSG tagMsg;
#if PATCH_SKIP_CD_CHECK == 0
  char filenameToBeLoaded[48];
  char currentDirectory[128];
#endif
#if defined(SDL_PLATFORM_IOS) || defined(__IPHONEOS__) || !defined(_MSC_VER)
  HWND hWndParent;
  HMENU hMenu;
  LPVOID lpParam;
  int32_t nWidth;
  int32_t nHeight;
#endif

  (void)hPrevInstance;
  (void)lpCmdLine;
  (void)nShowCmd;

  GameFullscreenWindow = FindWindowA(s_PumpkinSoft, nullptr);
  if (GameFullscreenWindow != (HWND) nullptr) {
    SetForegroundWindow(GameFullscreenWindow);
    return 0;
  }
  windowClass.style = 0;
  windowClass.lpfnWndProc = GameLoopCallback;
  windowClass.cbClsExtra = 0;
  windowClass.cbWndExtra = 0;
  windowClass.hInstance = param_1;
  windowClass.hIcon = LoadIconA(param_1, (LPCSTR)0x29a);
  windowClass.hCursor = (HCURSOR) nullptr;
  windowClass.hbrBackground = (HBRUSH)GetStockObject(4);
  windowClass.lpszMenuName = (LPCSTR) nullptr;
  windowClass.lpszClassName = s_PumpkinSoft;
  registerClassResult = RegisterClassA(&windowClass);
  if (registerClassResult == 0) {
    PostQuitMessage(0);
  }
#if PATCH_SKIP_CD_CHECK == 0
  SHORT asyncKeyState;
  char* filenameCopyFrom;
  UINT driveType;
  int32_t driveAsInteger;
  FILE* cdFile;
  int32_t i;

  cdFile = nullptr;

  strcpy(currentDirectory, GetCommandLineA());

  for (i = 1; (currentDirectory[i] != '"') && (currentDirectory[i] != '\0'); i++) {
  }
  currentDirectory[i] = '\0';

  filenameCopyFrom = strrchr(currentDirectory, '\\');
  strcpy(filenameCopyFrom, (char*)&lpCaption);

  SetCurrentDirectoryA(currentDirectory + 1);
  strcpy(filenameToBeLoaded, s_c___hazard_pa_);

  do {
    while (true) {
      asyncKeyState = GetAsyncKeyState(VirtualKey_F);
      if ((((asyncKeyState != 0) && (asyncKeyState = GetAsyncKeyState(VirtualKey_U), asyncKeyState != 0)) && (asyncKeyState = GetAsyncKeyState(VirtualKey_C), asyncKeyState != 0)) && (asyncKeyState = GetAsyncKeyState(VirtualKey_K), asyncKeyState != 0)) {
        goto label_process_pak_files;
      }
      for (driveAsInteger = 'C'; driveAsInteger <= 'Z'; driveAsInteger = driveAsInteger + 1) {
        if (cdFile != (FILE*)nullptr) {
          goto label_close_cd_file;
        }
        filenameToBeLoaded[0] = (CHAR)driveAsInteger;
        driveRoot[0] = (CHAR)driveAsInteger;
        driveType = GetDriveTypeA(driveRoot);
        if (driveType == 5) {
          cdFile = fopen(filenameToBeLoaded, s_rb);
        }
      }
      if (cdFile != (FILE*)nullptr) {
        break;
      }
      if (MessageBoxA(GameFullscreenWindow, s__Please_Insert_a_Hazard_CD_Disk, (LPCSTR)&lpCaption, 1) == 2) {
        return 0;
      }
    }
  label_close_cd_file:
    fclose(cdFile);
  } while (cdFile == (FILE*)nullptr);

label_process_pak_files:
  ProcessPakFile(filenameToBeLoaded);
  strcpy(filenameToBeLoaded + 3, s__visual_pa_);
  ProcessPakFile(filenameToBeLoaded);
#endif

#if defined(SDL_PLATFORM_IOS) || defined(__IPHONEOS__)
  lpParam = (LPVOID) nullptr;
  hMenu = (HMENU) nullptr;
  hWndParent = (HWND) nullptr;

  nHeight = GetSystemMetrics(1);
  nWidth = GetSystemMetrics(0);
  GameFullscreenWindow = CreateWindowExA(0, s_PumpkinSoft, s__HAZARD__Pumpkin_Soft, 0x80880000, 0, 0, nWidth, nHeight, hWndParent, hMenu, param_1, lpParam);

  InitPakPaths();

  char* pref = SDL_GetPrefPath("yourorg", "hazardrevenge");
  if (pref) {
    std::string logPath = std::string(pref) + "debug.log";
    freopen(logPath.c_str(), "w", stderr);
    freopen(logPath.c_str(), "w", stdout);
    SDL_free(pref);
  }
  ProcessPakFile(s_visual_pak);
  ProcessPakFile(s_hazard_pak);
  ProcessPakFile(s_music_pak);
  ProcessPakFile(s_hpatch_001);
  ProcessPakFile(s_hpatch_002);
#elif defined(_MSC_VER)
  ProcessPakFile(s_visual_pak);
  ProcessPakFile(s_hazard_pak);
  ProcessPakFile(s_music_pak);
  ProcessPakFile(s_hpatch_001);
  ProcessPakFile(s_hpatch_002);
  GameFullscreenWindow = CreateWindowExA(0, s_PumpkinSoft, s__HAZARD__Pumpkin_Soft, 0x80880000, 0, 0, GetSystemMetrics(0), GetSystemMetrics(1), (HWND) nullptr, (HMENU) nullptr, param_1, (LPVOID) nullptr);
  ShowWindow(GameFullscreenWindow, 0);
#else
  ProcessPakFile(s_visual_pak);
  ProcessPakFile(s_hazard_pak);
  ProcessPakFile(s_music_pak);
  ProcessPakFile(s_hpatch_001);
  ProcessPakFile(s_hpatch_002);
  lpParam = (LPVOID) nullptr;
  hMenu = (HMENU) nullptr;
  hWndParent = (HWND) nullptr;

  nHeight = GetSystemMetrics(1);
  nWidth = GetSystemMetrics(0);
  GameFullscreenWindow = CreateWindowExA(0, s_PumpkinSoft, s__HAZARD__Pumpkin_Soft, 0x80880000, 0, 0, nWidth, nHeight, hWndParent, hMenu, param_1, lpParam);
#endif
  ValidateDirectXInstallation();
  InitializeSfxObject();
  InitializeMusicObject();
#ifdef _MSC_VER
  while (FlagGameIsRunning != 0) {
    if (PeekMessageA(&tagMsg, (HWND) nullptr, 0, 0, 0)) {
      if (!GetMessageA(&tagMsg, (HWND) nullptr, 0, 0)) {
        break;
      }
      TranslateMessage(&tagMsg);
      DispatchMessageA(&tagMsg);
    }
    else if (FlagRelatedToLoadingSfx != 0) {
      CoreGameLoop();
    }
  }
#else
  FlagRelatedToLoadingSfx = 1;
  GameStateFlag = 0;

  while (FlagGameIsRunning != 0) {
    if (PeekMessageA(&tagMsg, (HWND) nullptr, 0, 0, 1)) {
      if (tagMsg.message == WM_QUIT) {
        FlagGameIsRunning = 0;
      }
      else {
        TranslateMessage(&tagMsg);
        DispatchMessageA(&tagMsg);
      }
    }
    else {
      if (FlagRelatedToLoadingSfx != 0) {
        CoreGameLoop();
      }
    }
  }
#endif
  ShutDownMusicObject();
  ShutDownSfxObject();
  ReleaseDirectDraw();
  CloseWindow(GameFullscreenWindow);
  return tagMsg.wParam;
}
