

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <map>
#include <queue>
#include <string>
#include "winshim.h"

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

LPCSTR _lpClassName = nullptr;
LPCSTR _lpWindowName = nullptr;
DWORD g_lastError = ERROR_SUCCESS;

namespace {

bool g_shimInitialized = false;
std::map<HWND, PlatWindow*> g_hwndToWindow;
std::map<HWND, std::string> g_windowTitles;
std::map<HWND, LONG> g_windowStyles;
std::map<HWND, LPVOID> g_windowUserData;
std::queue<MSG> g_messageQueue;
int g_exitCode = 0;
bool g_quitPosted = false;
HWND g_nextHwnd = (HWND)0x1000;
uint32_t g_lastReportedButtons = 0;

std::map<HANDLE, bool> g_heaps;
HANDLE g_processHeap = (HANDLE)0x1;
std::map<HICON, std::string> g_icons;

HANDLE g_stdInput = nullptr;
HANDLE g_stdOutput = nullptr;
HANDLE g_stdError = nullptr;

void ClearMessage(LPMSG msg) {
  msg->hwnd = nullptr;
  msg->time = plat_ticks_ms();
  msg->message = 0;
  msg->wParam = 0;
  msg->lParam = 0;
  msg->pt.x = 0;
  msg->pt.y = 0;
}

} // namespace

void WinShimInit() {
  if (g_shimInitialized) {
    return;
  }
  plat_init();
  WinShimDSoundInit();
  g_heaps[g_processHeap] = true;
  g_shimInitialized = true;
}

void WinShimShutdown() {
  if (!g_shimInitialized) {
    return;
  }
  for (auto& pair : g_hwndToWindow) {
    plat_window_destroy(pair.second);
  }
  g_hwndToWindow.clear();
  plat_shutdown();
  g_shimInitialized = false;
}

PlatWindow* WinShimWindow(HWND hwnd) {
  auto it = g_hwndToWindow.find(hwnd);
  return (it != g_hwndToWindow.end()) ? it->second : nullptr;
}

HWND WinShimFirstWindow() {
  return g_hwndToWindow.empty() ? nullptr : g_hwndToWindow.begin()->first;
}

int lstrcmp(LPCSTR a, LPCSTR b) {
  return strcmp(a, b);
}

void __amsg_exit(int rterrnum) {
  exit(rterrnum);
}

void _amsg_exit(int rterrnum) {
  exit(rterrnum);
}

void GetLocalTime(SYSTEMTIME* lpSystemTime) {
  time_t now = time(nullptr);
  struct tm* t = localtime(&now);
  lpSystemTime->wYear = t->tm_year + 1900;
  lpSystemTime->wMonth = t->tm_mon + 1;
  lpSystemTime->wDayOfWeek = t->tm_wday;
  lpSystemTime->wDay = t->tm_mday;
  lpSystemTime->wHour = t->tm_hour;
  lpSystemTime->wMinute = t->tm_min;
  lpSystemTime->wSecond = t->tm_sec;
  lpSystemTime->wMilliseconds = 0;
}

void Sleep(DWORD dwMilliseconds) { plat_sleep_ms(dwMilliseconds); }

DWORD GetTickCount() { return (DWORD)plat_ticks_ms(); }

HCURSOR SetCursor(HCURSOR hCursor) {
  if (ARGV_PLAY_IN_FULLSCREEN) {
    plat_cursor_show(false);
  }

  if (hCursor == (HCURSOR)IDC_ARROW) {
    plat_cursor_set(PLAT_CURSOR_DEFAULT);
  }
  else if (hCursor == (HCURSOR)IDC_WAIT) {
    plat_cursor_set(PLAT_CURSOR_WAIT);
  }
  else if (hCursor == (HCURSOR)IDC_CROSS) {
    plat_cursor_set(PLAT_CURSOR_CROSSHAIR);
  }
  else if (hCursor == (HCURSOR)IDC_HAND) {
    plat_cursor_set(PLAT_CURSOR_POINTER);
  }

  return hCursor;
}

HCURSOR LoadCursorA(HINSTANCE hInstance, LPCSTR lpCursorName) {
  return (HCURSOR)lpCursorName;
}

BOOL GetCursorPos(LPPOINT lpPoint) {
  if (!lpPoint) {
    return FALSE;
  }
  int x = 0;
  int y = 0;
  plat_cursor_pos(&x, &y);
  lpPoint->x = x;
  lpPoint->y = y;
  return TRUE;
}

extern int FlagCursorRelated;

static SHORT ReportMouseButtonState(uint32_t buttonMask, bool down) {
  uint32_t previous = g_lastReportedButtons;
  if (down) {
    g_lastReportedButtons |= buttonMask;
  }
  else {
    g_lastReportedButtons &= ~buttonMask;
  }

  if (plat_has_touch_overlay() && (g_lastReportedButtons & ~previous) != 0) {
    FlagCursorRelated = -1;
  }
  return down ? (SHORT)0x8000 : (SHORT)0;
}

SHORT GetAsyncKeyState(int vKey) {
  bool down = plat_key_down(vKey);
  if (vKey == VK_LBUTTON) {
    return ReportMouseButtonState(0x1, down);
  }
  if (vKey == VK_RBUTTON) {
    return ReportMouseButtonState(0x2, down);
  }
  return down ? (SHORT)0x8000 : (SHORT)0;
}

HWND CreateWindowExA(DWORD dwExStyle, LPCSTR lpClassName, LPCSTR lpWindowName,
                     DWORD dwStyle, int X, int Y, int nWidth, int nHeight,
                     HWND hWndParent, HMENU hMenu, HINSTANCE hInstance,
                     LPVOID lpParam) {
  _lpClassName = lpClassName;
  _lpWindowName = lpWindowName;

  WinShimInit();

  int flags = 0;
  if (ARGV_PLAY_IN_FULLSCREEN) {
    if (dwStyle & WS_POPUP) {
      flags |= PLAT_WINDOW_BORDERLESS;
    }
    flags |= PLAT_WINDOW_FULLSCREEN;
  }
  if (dwStyle & WS_THICKFRAME) {
    flags |= PLAT_WINDOW_RESIZABLE;
  }

  int winX = (X != CW_USEDEFAULT && X != 0) ? X : PLAT_POS_CENTERED;
  int winY = (Y != CW_USEDEFAULT && Y != 0) ? Y : PLAT_POS_CENTERED;
  int winW = (ARGV_PLAY_IN_FULLSCREEN && nWidth > 0) ? nWidth : logicalWidth;
  int winH = (ARGV_PLAY_IN_FULLSCREEN && nHeight > 0) ? nHeight : logicalHeight;

  const char* title = lpWindowName ? lpWindowName : "Window";
  PlatWindow* window = plat_window_create(title, winX, winY, winW, winH, flags);
  if (!window) {
    g_lastError = ERROR_ACCESS_DENIED;
    return nullptr;
  }

  plat_window_set_grab(window, ARGV_PLAY_IN_FULLSCREEN);
  if (ARGV_PLAY_IN_FULLSCREEN) {
    plat_cursor_show(false);
  }

  HWND hwnd = g_nextHwnd;
  g_nextHwnd = (HWND)((size_t)g_nextHwnd + 1);

  g_hwndToWindow[hwnd] = window;
  g_windowTitles[hwnd] = title;
  g_windowStyles[hwnd] = dwStyle;

  return hwnd;
}

BOOL ShowWindow(HWND hWnd, int nCmdShow) {
  PlatWindow* window = WinShimWindow(hWnd);
  if (!window) {
    return FALSE;
  }

  switch (nCmdShow) {
  case SW_HIDE:
    plat_window_hide(window);
    break;

  case SW_SHOW:
    plat_window_show(window);
    plat_window_raise(window);
    plat_window_set_grab(window, ARGV_PLAY_IN_FULLSCREEN);
    if (ARGV_PLAY_IN_FULLSCREEN) {
      plat_cursor_show(false);
    }
    break;

  case SW_MINIMIZE:
    plat_window_minimize(window);
    break;

  case SW_RESTORE:
    plat_window_restore(window);
    break;
  }

  return TRUE;
}

BOOL CloseWindow(HWND hWnd) {
  PlatWindow* window = WinShimWindow(hWnd);
  if (!window) {
    return FALSE;
  }

  plat_window_destroy(window);

  g_hwndToWindow.erase(hWnd);
  g_windowTitles.erase(hWnd);
  g_windowStyles.erase(hWnd);
  g_windowUserData.erase(hWnd);

  return TRUE;
}

LONG GetWindowLongA(HWND hWnd, int nIndex) {
  if (nIndex == GWL_STYLE) {
    auto it = g_windowStyles.find(hWnd);
    return (it != g_windowStyles.end()) ? it->second : 0;
  }
  else if (nIndex == GWL_USERDATA) {
    auto it = g_windowUserData.find(hWnd);
    return (LONG)(size_t)(it != g_windowUserData.end() ? it->second : nullptr);
  }
  return 0;
}

LONG SetWindowLongA(HWND hWnd, int nIndex, LONG dwNewLong) {
  LONG oldValue = GetWindowLongA(hWnd, nIndex);

  if (nIndex == GWL_STYLE) {
    g_windowStyles[hWnd] = dwNewLong;
  }
  else if (nIndex == GWL_USERDATA) {
    g_windowUserData[hWnd] = (LPVOID)(size_t)dwNewLong;
  }

  return oldValue;
}

BOOL RegisterClassA(const WNDCLASSA* lpWndClass) {
  return TRUE;
}

HWND FindWindowA(LPCSTR lpClassName, LPCSTR lpWindowName) {
  if (lpWindowName) {
    for (auto& pair : g_windowTitles) {
      if (pair.second == lpWindowName) {
        return pair.first;
      }
    }
  }
  return nullptr;
}

BOOL SetForegroundWindow(HWND hWnd) {
  PlatWindow* window = WinShimWindow(hWnd);
  if (!window) {
    return FALSE;
  }
  plat_window_raise(window);
  return TRUE;
}

int GetSystemMetrics(int nIndex) {
  WinShimInit();

  int width = 0;
  int height = 0;
  if (!plat_display_size(&width, &height)) {
    return (nIndex == SM_CXSCREEN) ? logicalWidth : ((nIndex == SM_CYSCREEN) ? logicalHeight : 0);
  }

  switch (nIndex) {
  case SM_CXSCREEN:
    return width;
  case SM_CYSCREEN:
    return height;
  default:
    return 0;
  }
}

HGDIOBJ GetStockObject(int i) {
  return (HGDIOBJ)(size_t)(i + 1);
}

void PostQuitMessage(int nExitCode) {
  g_exitCode = nExitCode;
  g_quitPosted = true;

  MSG msg = {0};
  msg.message = WM_QUIT;
  msg.wParam = (WPARAM)(uintptr_t)nExitCode;
  g_messageQueue.push(msg);
}

static void TranslateEvent(const PlatEvent& event, LPMSG lpMsg) {
  switch (event.type) {
  case PLAT_EVENT_QUIT:
    PostQuitMessage(0);
    break;
  case PLAT_EVENT_KEY_DOWN:
    lpMsg->message = WM_KEYDOWN;
    lpMsg->wParam = (WPARAM)(uintptr_t)event.key;
    break;
  case PLAT_EVENT_KEY_UP:
    lpMsg->message = WM_KEYUP;
    lpMsg->wParam = (WPARAM)(uintptr_t)event.key;
    break;
  case PLAT_EVENT_MOUSE_DOWN:
    lpMsg->message = (event.button == PLAT_MOUSE_LEFT) ? WM_LBUTTONDOWN : 0;
    lpMsg->pt.x = (LONG)event.x;
    lpMsg->pt.y = (LONG)event.y;
    break;
  case PLAT_EVENT_MOUSE_UP:
    lpMsg->message = (event.button == PLAT_MOUSE_LEFT) ? WM_LBUTTONUP : 0;
    lpMsg->pt.x = (LONG)event.x;
    lpMsg->pt.y = (LONG)event.y;
    break;
  case PLAT_EVENT_MOUSE_MOTION:
    lpMsg->message = WM_MOUSEMOVE;
    lpMsg->pt.x = (LONG)event.x;
    lpMsg->pt.y = (LONG)event.y;
    break;
  case PLAT_EVENT_OTHER:
    break;
  }
}

BOOL GetMessageA(LPMSG lpMsg, HWND hWnd, UINT wMsgFilterMin,
                 UINT wMsgFilterMax) {
  WinShimInit();

  if (g_quitPosted && !g_messageQueue.empty()) {
    *lpMsg = g_messageQueue.front();
    g_messageQueue.pop();
    return FALSE;
  }

  PlatEvent event;
  if (plat_wait_event(&event)) {
    ClearMessage(lpMsg);
    if (event.type == PLAT_EVENT_QUIT) {
      PostQuitMessage(0);
      *lpMsg = g_messageQueue.front();
      g_messageQueue.pop();
      return FALSE;
    }
    TranslateEvent(event, lpMsg);
    return TRUE;
  }
  return FALSE;
}

BOOL PeekMessageA(LPMSG lpMsg, HWND hWnd, UINT wMsgFilterMin,
                  UINT wMsgFilterMax, UINT wRemoveMsg) {
  WinShimInit();

  if (!g_messageQueue.empty()) {
    *lpMsg = g_messageQueue.front();
    if (wRemoveMsg) {
      g_messageQueue.pop();
    }
    return TRUE;
  }

  PlatEvent event;
  if (plat_poll_event(&event, wRemoveMsg != 0) != PLAT_POLL_EVENT) {
    return FALSE;
  }

  ClearMessage(lpMsg);
  TranslateEvent(event, lpMsg);
  return TRUE;
}

LRESULT DispatchMessageA(const MSG* lpMsg) { return 0; }

BOOL TranslateMessage(const MSG* lpMsg) { return TRUE; }

LRESULT DefWindowProcA(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) { return 0; }

int MessageBoxA(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType) {
  WinShimInit();

  PlatButton buttons[2];
  int numButtons = 0;

  if (uType & MB_OKCANCEL) {
    buttons[0] = {PLAT_BUTTON_RETURN_DEFAULT, IDOK, "OK"};
    buttons[1] = {PLAT_BUTTON_ESCAPE_DEFAULT, IDCANCEL, "Cancel"};
    numButtons = 2;
  }
  else if (uType & MB_YESNO) {
    buttons[0] = {PLAT_BUTTON_RETURN_DEFAULT, IDYES, "Yes"};
    buttons[1] = {PLAT_BUTTON_ESCAPE_DEFAULT, IDNO, "No"};
    numButtons = 2;
  }
  else {
    buttons[0] = {PLAT_BUTTON_RETURN_DEFAULT, IDOK, "OK"};
    numButtons = 1;
  }

  PlatMessageKind kind = PLAT_MESSAGE_NONE;
  if (uType & MB_ICONERROR) {
    kind = PLAT_MESSAGE_ERROR;
  }
  else if (uType & MB_ICONWARNING) {
    kind = PLAT_MESSAGE_WARNING;
  }
  else if (uType & MB_ICONINFORMATION) {
    kind = PLAT_MESSAGE_INFORMATION;
  }

  return plat_message_box(WinShimWindow(hWnd), kind, lpCaption, lpText, buttons, numButtons);
}

LPVOID HeapAlloc(HANDLE hHeap, DWORD dwFlags, SIZE_T dwBytes) {
  void* ptr = malloc(dwBytes);
  if (ptr && (dwFlags & HEAP_ZERO_MEMORY)) {
    memset(ptr, 0, dwBytes);
  }
  return ptr;
}

BOOL HeapFree(HANDLE hHeap, DWORD dwFlags, LPVOID lpMem) {
  free(lpMem);
  return TRUE;
}

LPVOID HeapReAlloc(HANDLE hHeap, DWORD dwFlags, LPVOID lpMem, SIZE_T dwBytes) {
  return realloc(lpMem, dwBytes);
}

HANDLE HeapCreate(DWORD flOptions, SIZE_T dwInitialSize, SIZE_T dwMaximumSize) {
  HANDLE heap = (HANDLE)((size_t)g_nextHwnd);
  g_nextHwnd = (HWND)((size_t)g_nextHwnd + 1);
  g_heaps[heap] = true;
  return heap;
}

BOOL HeapDestroy(HANDLE hHeap) {
  g_heaps.erase(hHeap);
  return TRUE;
}

LPVOID VirtualAlloc(LPVOID lpAddress, SIZE_T dwSize, DWORD flAllocationType,
                    DWORD flProtect) {
  return malloc(dwSize);
}

BOOL VirtualFree(LPVOID lpAddress, SIZE_T dwSize, DWORD dwFreeType) {
  free(lpAddress);
  return TRUE;
}

HMODULE GetModuleHandleA(LPCSTR lpModuleName) {
  if (lpModuleName == nullptr) {
    return (HMODULE)0x400000;
  }
  return nullptr;
}

void* GetProcAddress(HMODULE hModule, LPCSTR lpProcName) {
  (void)hModule;
  (void)lpProcName;
  return nullptr;
}

DWORD GetVersion() { return 0x00000a00; }

void GetStartupInfoA(STARTUPINFOA* lpStartupInfo) {
  memset(lpStartupInfo, 0, sizeof(STARTUPINFOA));
  lpStartupInfo->cb = sizeof(STARTUPINFOA);
}

void ExitProcess(UINT uExitCode) {
  WinShimShutdown();
  exit(uExitCode);
}

HANDLE GetCurrentProcess() { return (HANDLE)0xffffffff; }

BOOL TerminateProcess(HANDLE hProcess, UINT uExitCode) {
  if (hProcess == GetCurrentProcess()) {
    ExitProcess(uExitCode);
  }
  return FALSE;
}

LPSTR GetCommandLineA() {
  static char commandLine[] = "\"c:\\\"";
  return commandLine;
}

BOOL ReadFile(HANDLE hFile, LPVOID lpBuffer, DWORD nNumberOfBytesToRead,
              DWORD* lpNumberOfBytesRead, void* lpOverlapped) {
  if (!hFile || hFile == INVALID_HANDLE_VALUE) {
    g_lastError = ERROR_INVALID_HANDLE;
    if (lpNumberOfBytesRead) {
      *lpNumberOfBytesRead = 0;
    }
    return FALSE;
  }

  FILE* fp = (FILE*)hFile;
  size_t bytesRead = fread(lpBuffer, 1, nNumberOfBytesToRead, fp);
  if (lpNumberOfBytesRead) {
    *lpNumberOfBytesRead = (DWORD)bytesRead;
  }

  if (bytesRead < nNumberOfBytesToRead) {
    if (feof(fp)) {
      return TRUE;
    }
    g_lastError = ERROR_READ_FAULT;
    return FALSE;
  }
  return TRUE;
}

BOOL WriteFile(HANDLE hFile, LPCVOID lpBuffer, DWORD nNumberOfBytesToWrite,
               DWORD* lpNumberOfBytesWritten, void* lpOverlapped) {
  if (!hFile || hFile == INVALID_HANDLE_VALUE) {
    g_lastError = ERROR_INVALID_HANDLE;
    if (lpNumberOfBytesWritten) {
      *lpNumberOfBytesWritten = 0;
    }
    return FALSE;
  }

  FILE* fp = (FILE*)hFile;
  size_t bytesWritten = fwrite(lpBuffer, 1, nNumberOfBytesToWrite, fp);
  if (lpNumberOfBytesWritten) {
    *lpNumberOfBytesWritten = (DWORD)bytesWritten;
  }

  if (bytesWritten < nNumberOfBytesToWrite) {
    g_lastError = ERROR_WRITE_FAULT;
    return FALSE;
  }
  return TRUE;
}

BOOL CloseHandle(HANDLE hObject) {
  if (hObject && hObject != INVALID_HANDLE_VALUE) {
    FILE* fp = (FILE*)hObject;
    return fclose(fp) == 0;
  }
  g_lastError = ERROR_INVALID_HANDLE;
  return FALSE;
}

DWORD SetFilePointer(HANDLE hFile, LONG lDistanceToMove,
                     LONG* lpDistanceToMoveHigh, DWORD dwMoveMethod) {
  if (!hFile || hFile == INVALID_HANDLE_VALUE) {
    g_lastError = ERROR_INVALID_HANDLE;
    return INVALID_SET_FILE_POINTER;
  }

  FILE* fp = (FILE*)hFile;
  int whence;
  switch (dwMoveMethod) {
  case FILE_BEGIN:
    whence = SEEK_SET;
    break;
  case FILE_CURRENT:
    whence = SEEK_CUR;
    break;
  case FILE_END:
    whence = SEEK_END;
    break;
  default:
    g_lastError = ERROR_INVALID_PARAMETER;
    return INVALID_SET_FILE_POINTER;
  }

  if (fseek(fp, lDistanceToMove, whence) != 0) {
    g_lastError = ERROR_IO_DEVICE;
    return INVALID_SET_FILE_POINTER;
  }

  long new_pos = ftell(fp);
  if (new_pos < 0) {
    g_lastError = ERROR_IO_DEVICE;
    return INVALID_SET_FILE_POINTER;
  }
  return (DWORD)new_pos;
}

BOOL SetEndOfFile(HANDLE hFile) {
  if (!hFile || hFile == INVALID_HANDLE_VALUE) {
    g_lastError = ERROR_INVALID_HANDLE;
    return FALSE;
  }
  FILE* fp = (FILE*)hFile;
  long pos = ftell(fp);
  if (pos < 0) {
    g_lastError = ERROR_IO_DEVICE;
    return FALSE;
  }
  fflush(fp);
#ifdef _WIN32
  return _chsize(_fileno(fp), pos) == 0;
#else
  return ftruncate(fileno(fp), pos) == 0;
#endif
}

BOOL FlushFileBuffers(HANDLE hFile) {
  if (!hFile || hFile == INVALID_HANDLE_VALUE) {
    g_lastError = ERROR_INVALID_HANDLE;
    return FALSE;
  }
  FILE* fp = (FILE*)hFile;
  return fflush(fp) == 0;
}

DWORD GetLastError() { return g_lastError; }

BOOL SetCurrentDirectoryA(LPCSTR lpPathName) {
  std::error_code error;
  std::filesystem::current_path(lpPathName, error);
  return !error;
}

UINT GetDriveTypeA(LPCSTR lpRootPathName) {
  std::error_code error;
  if (std::filesystem::exists(lpRootPathName ? lpRootPathName : "/", error)) {
    return DRIVE_FIXED;
  }
  return DRIVE_UNKNOWN;
}

int WideCharToMultiByte(UINT CodePage, DWORD dwFlags,
                        const wchar_t* lpWideCharStr,
                        int cchWideChar, LPSTR lpMultiByteStr, int cbMultiByte,
                        LPCSTR lpDefaultChar, BOOL* lpUsedDefaultChar) {
  if (cbMultiByte == 0) {
    return cchWideChar * 4;
  }
  wcstombs(lpMultiByteStr, lpWideCharStr, cbMultiByte);
  return (int)strlen(lpMultiByteStr);
}

int MultiByteToWideChar(UINT CodePage, DWORD dwFlags, LPCSTR lpMultiByteStr,
                        int cbMultiByte, wchar_t* lpWideCharStr,
                        int cchWideChar) {
  if (cchWideChar == 0) {
    return (int)strlen(lpMultiByteStr) + 1;
  }
  mbstowcs(lpWideCharStr, lpMultiByteStr, cchWideChar);
  return (int)wcslen(lpWideCharStr);
}

#ifdef _WIN32
#define SHIM_ENVIRON _environ
#else
extern char** environ;
#define SHIM_ENVIRON environ
#endif

LPSTR GetEnvironmentStrings() {
  static std::string envBlock;
  envBlock.clear();
  for (char** env = SHIM_ENVIRON; env && *env; ++env) {
    envBlock += *env;
    envBlock += '\0';
  }
  envBlock += '\0';
  return const_cast<char*>(envBlock.c_str());
}

BOOL FreeEnvironmentStringsA(LPSTR penv) { return TRUE; }

LPWSTR GetEnvironmentStringsW() { return NULL; }

BOOL FreeEnvironmentStringsW(LPWSTR penv) { return TRUE; }

DWORD GetFileType(HANDLE hFile) {
  (void)hFile;
  return 1;
}

void SetHandleCount(UINT uNumber) { (void)uNumber; }

UINT GetOEMCP() { return 0; }

UINT GetACP() { return 0; }

BOOL GetCPInfo(UINT CodePage, LPCPINFO lpCPInfo) { return TRUE; }

HICON LoadIconA(HINSTANCE hInstance, LPCSTR lpIconName) {
  WinShimInit();

  std::string key;
  if ((size_t)lpIconName <= 0xffff) {
    key = "#" + std::to_string((size_t)lpIconName);
  }
  else {
    std::error_code error;
    std::string iconPath = lpIconName;
    size_t ico = iconPath.find(".ico");
    if (ico != std::string::npos) {
      iconPath.replace(ico, 4, ".bmp");
    }
    else if (iconPath.find(".bmp") == std::string::npos) {
      iconPath += ".bmp";
    }
    if (!std::filesystem::exists(lpIconName, error) && !std::filesystem::exists(iconPath, error)) {
      g_lastError = ERROR_FILE_NOT_FOUND;
      return nullptr;
    }
    key = iconPath;
  }

  HICON hIcon = (HICON)(0x10000 + g_icons.size());
  g_icons[hIcon] = key;
  g_lastError = ERROR_SUCCESS;
  return hIcon;
}

HANDLE CreateFileA(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
                   SECURITY_ATTRIBUTES* lpSecurityAttributes,
                   DWORD dwCreationDisposition,
                   DWORD dwFlagsAndAttributes, HANDLE hTemplateFile) {
  if (!lpFileName) {
    g_lastError = ERROR_INVALID_HANDLE;
    return INVALID_HANDLE_VALUE;
  }

  const char* mode = nullptr;

  if (dwCreationDisposition == CREATE_ALWAYS) {
    mode = (dwDesiredAccess & GENERIC_WRITE) ? "w+b" : "wb";
  }
  else if (dwCreationDisposition == CREATE_NEW) {
    mode = (dwDesiredAccess & GENERIC_WRITE) ? "w+bx" : "wbx";
  }
  else if (dwCreationDisposition == OPEN_EXISTING) {
    mode = (dwDesiredAccess & GENERIC_WRITE) ? "r+b" : "rb";
  }
  else if (dwCreationDisposition == OPEN_ALWAYS) {
    mode = (dwDesiredAccess & GENERIC_WRITE) ? "a+b" : "rb";
  }
  else if (dwCreationDisposition == TRUNCATE_EXISTING) {
    mode = (dwDesiredAccess & GENERIC_WRITE) ? "w+b" : "wb";
  }
  else {
    mode = "rb";
  }

  FILE* fp = fopen(lpFileName, mode);
  if (!fp) {
    g_lastError = ERROR_FILE_NOT_FOUND;
    return INVALID_HANDLE_VALUE;
  }

  g_lastError = ERROR_SUCCESS;
  return (HANDLE)fp;
}

BOOL SetStdHandle(DWORD nStdHandle, HANDLE hHandle) {
  switch (nStdHandle) {
  case STD_INPUT_HANDLE:
    g_stdInput = hHandle;
    return TRUE;
  case STD_OUTPUT_HANDLE:
    g_stdOutput = hHandle;
    return TRUE;
  case STD_ERROR_HANDLE:
    g_stdError = hHandle;
    return TRUE;
  default:
    g_lastError = ERROR_INVALID_HANDLE;
    return FALSE;
  }
}

HANDLE GetStdHandle(DWORD nStdHandle) {
  switch (nStdHandle) {
  case STD_INPUT_HANDLE:
    return g_stdInput ? g_stdInput : (HANDLE)stdin;
  case STD_OUTPUT_HANDLE:
    return g_stdOutput ? g_stdOutput : (HANDLE)stdout;
  case STD_ERROR_HANDLE:
    return g_stdError ? g_stdError : (HANDLE)stderr;
  default:
    g_lastError = ERROR_INVALID_HANDLE;
    return INVALID_HANDLE_VALUE;
  }
}

int __cdecl _strcmpi(char* _Str1, char* _Str2) {
  const unsigned char* a = (const unsigned char*)_Str1;
  const unsigned char* b = (const unsigned char*)_Str2;
  while (*a && std::tolower(*a) == std::tolower(*b)) {
    ++a;
    ++b;
  }
  return std::tolower(*a) - std::tolower(*b);
}
