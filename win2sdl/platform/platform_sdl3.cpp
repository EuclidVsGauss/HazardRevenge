

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <vector>
#include <SDL3/SDL.h>
#define SDL_MAIN_NOIMPL
#include <SDL3/SDL_main.h>
#include "platform.h"
#include "touch_overlay.h"
#ifdef SDL_PLATFORM_EMSCRIPTEN
#include <emscripten.h>
#endif

namespace {

const int logicalWidth = 640;
const int logicalHeight = 480;

bool g_initialized = false;
bool g_fullscreen = false;

SDL_Window* g_mainWindow = nullptr;
std::map<SDL_Window*, SDL_Renderer*> g_renderers;
std::map<PlatCursor, SDL_Cursor*> g_cursors;

SDL_AudioStream* g_audioStream = nullptr;
SDL_AudioSpec g_audioSpec;
SDL_Mutex* g_audioMutex = nullptr;
PlatMixFn g_mixer = nullptr;

#if TOUCH_OVERLAY_ENABLED
std::deque<SDL_Event> g_deferredEvents;
#endif

SDL_Window* ToSDL(PlatWindow* window) { return (SDL_Window*)window; }

#ifdef SDL_PLATFORM_EMSCRIPTEN

Uint64 g_lastYieldMs = 0;

void WebYield(uint32_t ms) {
  emscripten_sleep(ms);
  g_lastYieldMs = SDL_GetTicks();
}

void WebYieldIfBusy() {
  if (SDL_GetTicks() - g_lastYieldMs > 30) {
    WebYield(0);
  }
}
#endif

SDL_Renderer* RendererFor(SDL_Window* window) {
  auto it = g_renderers.find(window);
  if (it != g_renderers.end()) {
    return it->second;
  }
  SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
  if (!renderer) {
    fprintf(stderr, "platform: SDL_CreateRenderer failed: %s\n", SDL_GetError());
    return nullptr;
  }
  SDL_SetRenderVSync(renderer, 1);
  SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
  g_renderers[window] = renderer;

  int winW = 0, winH = 0, outW = 0, outH = 0;
  SDL_GetWindowSize(window, &winW, &winH);
  SDL_GetCurrentRenderOutputSize(renderer, &outW, &outH);
  fprintf(stderr, "platform: video=%s renderer=%s window=%dx%d output=%dx%d density=%.2f fullscreen=%d\n",
          SDL_GetCurrentVideoDriver(), SDL_GetRendererName(renderer), winW, winH, outW, outH,
          SDL_GetWindowPixelDensity(window), (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0);
  fflush(stderr);
  return renderer;
}

SDL_FRect GameRect(int* winWOut, int* winHOut) {
  int winW = logicalWidth, winH = logicalHeight;
  if (g_mainWindow) {
    SDL_GetWindowSize(g_mainWindow, &winW, &winH);
  }
  float scale = std::min((float)winW / (float)logicalWidth, (float)winH / (float)logicalHeight);
  float gameW = (float)logicalWidth * scale;
  float gameH = (float)logicalHeight * scale;
  if (winWOut) {
    *winWOut = winW;
  }
  if (winHOut) {
    *winHOut = winH;
  }
  return {(winW - gameW) * 0.5f, (winH - gameH) * 0.5f, gameW, gameH};
}

void SDLCALL AudioCallback(void* userdata, SDL_AudioStream* stream, int additional_amount, int total_amount) {
  (void)userdata;
  (void)total_amount;
  if (additional_amount <= 0 || !g_audioMutex) {
    return;
  }

  SDL_LockMutex(g_audioMutex);

  int numFrames = additional_amount / 4;
  std::vector<float> mixBuffer((size_t)numFrames * 2, 0.0f);
  if (g_mixer) {
    g_mixer(mixBuffer.data(), numFrames);
  }

  std::vector<Sint16> out((size_t)numFrames * 2);
  for (int i = 0; i < numFrames * 2; ++i) {
    float sample = std::clamp(mixBuffer[i], -1.0f, 1.0f);
    out[i] = (Sint16)(sample * 32767.0f);
  }
  SDL_PutAudioStreamData(stream, out.data(), additional_amount);

  SDL_UnlockMutex(g_audioMutex);
}

void FillEvent(const SDL_Event& in, PlatEvent* out) {
  out->type = PLAT_EVENT_OTHER;
  out->key = 0;
  out->button = 0;
  out->x = 0.0f;
  out->y = 0.0f;
  switch (in.type) {
  case SDL_EVENT_QUIT:
    out->type = PLAT_EVENT_QUIT;
    break;
  case SDL_EVENT_KEY_DOWN:
    out->type = PLAT_EVENT_KEY_DOWN;
    out->key = (int)in.key.key;
    break;
  case SDL_EVENT_KEY_UP:
    out->type = PLAT_EVENT_KEY_UP;
    out->key = (int)in.key.key;
    break;
  case SDL_EVENT_MOUSE_BUTTON_DOWN:
    out->type = PLAT_EVENT_MOUSE_DOWN;
    out->button = (in.button.button == SDL_BUTTON_LEFT) ? PLAT_MOUSE_LEFT : (int)in.button.button + 100;
    out->x = in.button.x;
    out->y = in.button.y;
    break;
  case SDL_EVENT_MOUSE_BUTTON_UP:
    out->type = PLAT_EVENT_MOUSE_UP;
    out->button = (in.button.button == SDL_BUTTON_LEFT) ? PLAT_MOUSE_LEFT : (int)in.button.button + 100;
    out->x = in.button.x;
    out->y = in.button.y;
    break;
  case SDL_EVENT_MOUSE_MOTION:
    out->type = PLAT_EVENT_MOUSE_MOTION;
    out->x = in.motion.x;
    out->y = in.motion.y;
    break;
  default:
    break;
  }
}

} // namespace

void plat_init() {
  if (g_initialized) {
    return;
  }
  SDL_SetMainReady();

#ifdef SDL_PLATFORM_WINDOWS

  if (SDL_SharedObject* ntdll = SDL_LoadObject("ntdll.dll")) {
    if (SDL_LoadFunction(ntdll, "wine_get_version")) {
      SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    }
    SDL_UnloadObject(ntdll);
  }
#endif

  if (!SDL_Init(SDL_INIT_VIDEO)) {
    printf("FATAL: SDL_Init(VIDEO) failed: %s\n", SDL_GetError());
    abort();
  }
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
    printf("WARNING: SDL audio init failed, running without audio: %s\n", SDL_GetError());
  }

  g_audioMutex = SDL_CreateMutex();

  SDL_zero(g_audioSpec);
  g_audioSpec.freq = 44100;
  g_audioSpec.format = SDL_AUDIO_S16;
  g_audioSpec.channels = 2;

  g_audioStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &g_audioSpec, AudioCallback, nullptr);
  if (!g_audioStream) {
    printf("WARNING: Failed to open SDL audio stream: %s\n", SDL_GetError());
  }
  else if (!SDL_ResumeAudioStreamDevice(g_audioStream)) {
    printf("WARNING: Failed to resume audio stream: %s\n", SDL_GetError());
  }

  SDL_HideCursor();

#if TOUCH_OVERLAY_ENABLED
  TouchOverlay_Init();
#endif

  g_initialized = true;
}

void plat_shutdown() {
  if (!g_initialized) {
    return;
  }
  if (g_audioStream) {
    SDL_DestroyAudioStream(g_audioStream);
    g_audioStream = nullptr;
  }
  if (g_audioMutex) {
    SDL_DestroyMutex(g_audioMutex);
    g_audioMutex = nullptr;
  }
  for (auto& pair : g_renderers) {
    SDL_DestroyRenderer(pair.second);
  }
  g_renderers.clear();
  for (auto& pair : g_cursors) {
    SDL_DestroyCursor(pair.second);
  }
  g_cursors.clear();
  if (g_mainWindow) {
    SDL_DestroyWindow(g_mainWindow);
    g_mainWindow = nullptr;
  }
  SDL_Quit();
  g_initialized = false;
}

bool plat_is_initialized() { return g_initialized; }

const char* plat_last_error() { return SDL_GetError(); }

bool plat_has_touch_overlay() { return TOUCH_OVERLAY_ENABLED != 0; }

PlatWindow* plat_window_create(const char* title, int x, int y, int width, int height, int flags) {
  SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
  SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");
  plat_init();

  SDL_WindowFlags sdlFlags = 0;
  if (flags & PLAT_WINDOW_BORDERLESS) {
    sdlFlags |= SDL_WINDOW_BORDERLESS;
  }
  if (flags & PLAT_WINDOW_RESIZABLE) {
    sdlFlags |= SDL_WINDOW_RESIZABLE;
  }
  if (flags & PLAT_WINDOW_FULLSCREEN) {
    sdlFlags |= SDL_WINDOW_FULLSCREEN;
  }

  SDL_Window* window = SDL_CreateWindow(title ? title : "Window", width, height, sdlFlags);
  if (!window) {
    return nullptr;
  }
  SDL_SetWindowPosition(window, x == PLAT_POS_CENTERED ? (int)SDL_WINDOWPOS_CENTERED : x,
                        y == PLAT_POS_CENTERED ? (int)SDL_WINDOWPOS_CENTERED : y);

  if (!g_mainWindow) {
    g_mainWindow = window;
    g_fullscreen = (flags & PLAT_WINDOW_FULLSCREEN) != 0;
  }
  return (PlatWindow*)window;
}

void plat_window_destroy(PlatWindow* window) {
  SDL_Window* sdlWindow = ToSDL(window);
  if (!sdlWindow) {
    return;
  }
  auto it = g_renderers.find(sdlWindow);
  if (it != g_renderers.end()) {
    SDL_DestroyRenderer(it->second);
    g_renderers.erase(it);
  }
  SDL_DestroyWindow(sdlWindow);
  if (sdlWindow == g_mainWindow) {
    g_mainWindow = nullptr;
  }
}

void plat_window_show(PlatWindow* window) { SDL_ShowWindow(ToSDL(window)); }

void plat_window_hide(PlatWindow* window) { SDL_HideWindow(ToSDL(window)); }

void plat_window_raise(PlatWindow* window) { SDL_RaiseWindow(ToSDL(window)); }

void plat_window_minimize(PlatWindow* window) { SDL_MinimizeWindow(ToSDL(window)); }

void plat_window_restore(PlatWindow* window) { SDL_RestoreWindow(ToSDL(window)); }

void plat_window_set_grab(PlatWindow* window, bool grab) {
  SDL_SetWindowMouseGrab(ToSDL(window), grab);
  SDL_SetWindowKeyboardGrab(ToSDL(window), grab);
}

void plat_window_set_size(PlatWindow* window, int width, int height) { SDL_SetWindowSize(ToSDL(window), width, height); }

bool plat_window_is_fullscreen(PlatWindow* window) {
  return (SDL_GetWindowFlags(ToSDL(window)) & SDL_WINDOW_FULLSCREEN) != 0;
}

const char* plat_window_title(PlatWindow* window) { return SDL_GetWindowTitle(ToSDL(window)); }

bool plat_display_size(int* width, int* height) {
  plat_init();
  const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
  if (!mode) {
    return false;
  }
  *width = mode->w;
  *height = mode->h;
  return true;
}

void plat_cursor_show(bool show) {
  if (show) {
    SDL_ShowCursor();
  }
  else {
    SDL_HideCursor();
  }
}

void plat_cursor_set(PlatCursor cursor) {
  if (g_fullscreen) {
    SDL_HideCursor();
  }
  SDL_Cursor*& sdlCursor = g_cursors[cursor];
  if (!sdlCursor) {
    SDL_SystemCursor id = SDL_SYSTEM_CURSOR_DEFAULT;
    switch (cursor) {
    case PLAT_CURSOR_DEFAULT:
      id = SDL_SYSTEM_CURSOR_DEFAULT;
      break;
    case PLAT_CURSOR_WAIT:
      id = SDL_SYSTEM_CURSOR_WAIT;
      break;
    case PLAT_CURSOR_CROSSHAIR:
      id = SDL_SYSTEM_CURSOR_CROSSHAIR;
      break;
    case PLAT_CURSOR_POINTER:
      id = SDL_SYSTEM_CURSOR_POINTER;
      break;
    }
    sdlCursor = SDL_CreateSystemCursor(id);
  }
  SDL_SetCursor(sdlCursor);
}

void plat_cursor_pos(int* x, int* y) {
  if (g_fullscreen) {
    SDL_HideCursor();
  }
  plat_pump_events();
#if TOUCH_OVERLAY_ENABLED
  TouchOverlay_MarkCursorSampled();
#endif

  static int lastGameX = -logicalWidth;
  static int lastGameY = -logicalHeight;

#if TOUCH_OVERLAY_ENABLED
  int touchX = 0;
  int touchY = 0;
  if (TouchOverlay_GetGameTouch(&touchX, &touchY)) {
    lastGameX = std::clamp(touchX, 0, logicalWidth - 1);
    lastGameY = std::clamp(touchY, 0, logicalHeight - 1);
    *x = lastGameX;
    *y = lastGameY;
    return;
  }
  if (TouchOverlay_IsAnyTouchActive()) {
    *x = lastGameX;
    *y = lastGameY;
    return;
  }
#endif

  float winX = 0.0f, winY = 0.0f;
  SDL_GetMouseState(&winX, &winY);
  SDL_FRect game = GameRect(nullptr, nullptr);
  float scale = game.w / (float)logicalWidth;
  float lx = (winX - game.x) / scale;
  float ly = (winY - game.y) / scale;

#if TOUCH_OVERLAY_ENABLED
  if (lx >= 0.0f && lx < (float)logicalWidth && ly >= 0.0f && ly < (float)logicalHeight) {
    lastGameX = (int)std::floor(lx);
    lastGameY = (int)std::floor(ly);
  }
#else
  lastGameX = std::clamp((int)std::floor(lx), 0, logicalWidth - 1);
  lastGameY = std::clamp((int)std::floor(ly), 0, logicalHeight - 1);
#endif

  *x = lastGameX;
  *y = lastGameY;
}

void plat_pump_events() {
#ifdef SDL_PLATFORM_EMSCRIPTEN
  WebYieldIfBusy();
#endif
  SDL_PumpEvents();
#if TOUCH_OVERLAY_ENABLED
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    if (!TouchOverlay_ProcessEvent(event)) {
      g_deferredEvents.push_back(event);
    }
  }
#endif
}

bool plat_key_down(int vk) {
  plat_pump_events();

#if TOUCH_OVERLAY_ENABLED
  if (TouchOverlay_IsKeyDown(vk)) {
    return true;
  }
  if (vk == PLAT_VK_LBUTTON) {
    if (TouchOverlay_IsGameTouchDown()) {
      return true;
    }
    if (TouchOverlay_HasActiveOverlayTouch() || TouchOverlay_IsAnyTouchActive()) {
      return false;
    }
  }
#endif

  const bool* state = SDL_GetKeyboardState(nullptr);
  switch (vk) {
  case PLAT_VK_ESCAPE:
    return state[SDL_SCANCODE_ESCAPE];
  case PLAT_VK_SPACE:
    return state[SDL_SCANCODE_SPACE];
  case PLAT_VK_LEFT:
    return state[SDL_SCANCODE_LEFT];
  case PLAT_VK_UP:
    return state[SDL_SCANCODE_UP];
  case PLAT_VK_RIGHT:
    return state[SDL_SCANCODE_RIGHT];
  case PLAT_VK_DOWN:
    return state[SDL_SCANCODE_DOWN];
  case PLAT_VK_SHIFT:
    return state[SDL_SCANCODE_LSHIFT] || state[SDL_SCANCODE_RSHIFT];
  case PLAT_VK_CONTROL:
    return state[SDL_SCANCODE_LCTRL] || state[SDL_SCANCODE_RCTRL];
  case PLAT_VK_LBUTTON:
    return (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_MASK(SDL_BUTTON_LEFT)) != 0;
  case PLAT_VK_RBUTTON:
    return (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_MASK(SDL_BUTTON_RIGHT)) != 0;
  case PLAT_VK_C:
    return state[SDL_SCANCODE_C];
  case PLAT_VK_F:
    return state[SDL_SCANCODE_F];
  case PLAT_VK_I:
    return state[SDL_SCANCODE_I];
  case PLAT_VK_K:
    return state[SDL_SCANCODE_K];
  case PLAT_VK_M:
    return state[SDL_SCANCODE_M];
  case PLAT_VK_P:
    return state[SDL_SCANCODE_P];
  case PLAT_VK_U:
    return state[SDL_SCANCODE_U];
  case PLAT_VK_W:
    return state[SDL_SCANCODE_W];
  case PLAT_VK_1:
    return state[SDL_SCANCODE_1];
  case PLAT_VK_2:
    return state[SDL_SCANCODE_2];
  case PLAT_VK_3:
    return state[SDL_SCANCODE_3];
  case PLAT_VK_4:
    return state[SDL_SCANCODE_4];
  case PLAT_VK_5:
    return state[SDL_SCANCODE_5];
  case PLAT_VK_F1:
    return state[SDL_SCANCODE_F1];
  case PLAT_VK_F2:
    return state[SDL_SCANCODE_F2];
  case PLAT_VK_F3:
    return state[SDL_SCANCODE_F3];
  case PLAT_VK_F4:
    return state[SDL_SCANCODE_F4];
  default:
    return false;
  }
}

PlatPollResult plat_poll_event(PlatEvent* event, bool remove) {
  SDL_Event sdlEvent;
#if TOUCH_OVERLAY_ENABLED
  if (!g_deferredEvents.empty()) {
    sdlEvent = g_deferredEvents.front();
    if (remove) {
      g_deferredEvents.pop_front();
    }
  }
  else
#endif
      if (SDL_PollEvent(&sdlEvent)) {
#if TOUCH_OVERLAY_ENABLED
    if (TouchOverlay_ProcessEvent(sdlEvent)) {
      return PLAT_POLL_CONSUMED;
    }
#endif
  }
  else {
    return PLAT_POLL_EMPTY;
  }
  FillEvent(sdlEvent, event);
  return PLAT_POLL_EVENT;
}

bool plat_wait_event(PlatEvent* event) {
  SDL_Event sdlEvent;
  if (!SDL_WaitEvent(&sdlEvent)) {
    return false;
  }
  FillEvent(sdlEvent, event);
  return true;
}

struct PlatTexture {
  SDL_Renderer* renderer;
  SDL_Texture* texture;
  int width;
  int height;
  std::vector<uint32_t> converted;
};

PlatTexture* plat_texture_create(PlatWindow* window, int width, int height) {
  SDL_Renderer* renderer = RendererFor(ToSDL(window));
  if (!renderer) {
    return nullptr;
  }
  PlatTexture* texture = new PlatTexture;
  texture->renderer = renderer;
  texture->width = width;
  texture->height = height;

  texture->converted.resize((size_t)width * height);
  texture->texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
  if (!texture->texture) {
    fprintf(stderr, "platform: SDL_CreateTexture(%dx%d XRGB8888) failed: %s\n", width, height, SDL_GetError());
    fflush(stderr);
  }
  return texture;
}

void plat_texture_destroy(PlatTexture* texture) {
  if (!texture) {
    return;
  }
  if (texture->texture) {
    SDL_DestroyTexture(texture->texture);
  }
  delete texture;
}

void plat_present(PlatTexture* texture, const void* pixels, int pitch) {
  static unsigned long frames = 0;
  static bool reported = false;
  ++frames;

  SDL_Renderer* renderer = texture->renderer;
  uint32_t* out = texture->converted.data();
  for (int y = 0; y < texture->height; ++y) {
    const uint16_t* row = (const uint16_t*)((const uint8_t*)pixels + (size_t)y * pitch);
    for (int x = 0; x < texture->width; ++x) {
      uint32_t c = row[x];
      uint32_t r = (c >> 11) & 0x1f, g = (c >> 5) & 0x3f, b = c & 0x1f;
      *out++ = 0xff000000u | ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
    }
  }
  bool ok = SDL_UpdateTexture(texture->texture, nullptr, texture->converted.data(), texture->width * 4);
  if (!ok && !reported) {
    fprintf(stderr, "platform: SDL_UpdateTexture failed: %s\n", SDL_GetError());
    reported = true;
  }

  int winW = 0, winH = 0;
  SDL_FRect gameDst = GameRect(&winW, &winH);

  SDL_SetRenderDrawColor(renderer, 15, 17, 23, 255);
  SDL_RenderClear(renderer);
  if (!SDL_RenderTexture(renderer, texture->texture, nullptr, &gameDst) && !reported) {
    fprintf(stderr, "platform: SDL_RenderTexture failed: %s\n", SDL_GetError());
    reported = true;
  }
  SDL_SetRenderDrawColor(renderer, 45, 52, 70, 255);
  SDL_RenderRect(renderer, &gameDst);

#if TOUCH_OVERLAY_ENABLED
  TouchOverlay_Render(renderer, winW, winH, gameDst);
#endif

  if (!SDL_RenderPresent(renderer) && !reported) {
    fprintf(stderr, "platform: SDL_RenderPresent failed: %s\n", SDL_GetError());
    reported = true;
  }

  if (frames == 1 || frames == 300) {

    int lit = 0;
    for (int y = 0; y < texture->height; ++y) {
      const uint16_t* row = (const uint16_t*)((const uint8_t*)pixels + (size_t)y * pitch);
      for (int x = 0; x < texture->width; ++x) {
        lit += row[x] != 0;
      }
    }
    int outW = 0, outH = 0;
    SDL_GetCurrentRenderOutputSize(renderer, &outW, &outH);
    fprintf(stderr, "platform: frame %lu presented, %d non-black pixels, window=%dx%d output=%dx%d dst=%.0f,%.0f %.0fx%.0f\n",
            frames, lit, winW, winH, outW, outH, gameDst.x, gameDst.y, gameDst.w, gameDst.h);
  }
  fflush(stderr);

#ifdef SDL_PLATFORM_EMSCRIPTEN

  WebYield(0);
#endif
}

void plat_audio_set_mixer(PlatMixFn mixer) {
  plat_audio_lock();
  g_mixer = mixer;
  plat_audio_unlock();
}

int plat_audio_rate() { return g_audioSpec.freq ? g_audioSpec.freq : 44100; }

void plat_audio_lock() {
  if (g_audioMutex) {
    SDL_LockMutex(g_audioMutex);
  }
}

void plat_audio_unlock() {
  if (g_audioMutex) {
    SDL_UnlockMutex(g_audioMutex);
  }
}

uint32_t plat_ticks_ms() {
#ifdef SDL_PLATFORM_EMSCRIPTEN
  WebYieldIfBusy();
#endif
  return (uint32_t)SDL_GetTicks();
}

void plat_sleep_ms(uint32_t ms) {
#ifdef SDL_PLATFORM_EMSCRIPTEN
  WebYield(ms);
#else
  SDL_Delay(ms);
#endif
}

int plat_message_box(PlatWindow* parent, PlatMessageKind kind, const char* title, const char* text,
                     const PlatButton* buttons, int buttonCount) {
  plat_init();

  std::vector<SDL_MessageBoxButtonData> sdlButtons;
  for (int i = 0; i < buttonCount; ++i) {
    SDL_MessageBoxButtonFlags flags = 0;
    if (buttons[i].flags & PLAT_BUTTON_RETURN_DEFAULT) {
      flags |= SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;
    }
    if (buttons[i].flags & PLAT_BUTTON_ESCAPE_DEFAULT) {
      flags |= SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT;
    }
    sdlButtons.push_back({flags, buttons[i].id, buttons[i].text});
  }

  SDL_MessageBoxData data;
  SDL_zero(data);
  switch (kind) {
  case PLAT_MESSAGE_ERROR:
    data.flags = SDL_MESSAGEBOX_ERROR;
    break;
  case PLAT_MESSAGE_WARNING:
    data.flags = SDL_MESSAGEBOX_WARNING;
    break;
  case PLAT_MESSAGE_INFORMATION:
    data.flags = SDL_MESSAGEBOX_INFORMATION;
    break;
  default:
    break;
  }
  data.window = ToSDL(parent);
  data.title = title;
  data.message = text;
  data.numbuttons = (int)sdlButtons.size();
  data.buttons = sdlButtons.data();

  int buttonId = 0;
  SDL_ShowMessageBox(&data, &buttonId);
  return buttonId;
}

const char* plat_base_path() {
  const char* base = SDL_GetBasePath();
  return base ? base : "";
}

bool plat_pref_path(const char* org, const char* app, std::string* path) {
  char* pref = SDL_GetPrefPath(org, app);
  if (!pref) {
    return false;
  }
  *path = pref;
  SDL_free(pref);
  return true;
}

bool plat_documents_path(std::string* path) {
  const char* documents = SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS);
  if (!documents) {
    return false;
  }
  *path = documents;
  return true;
}
