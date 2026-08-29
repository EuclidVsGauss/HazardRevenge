#ifndef HAZARD_PLATFORM_LAYER_H
#define HAZARD_PLATFORM_LAYER_H

#include <cstdint>
#include <string>

// Key codes use the Windows virtual-key numbering, which is what the game asks for.
enum PlatKey {
  PLAT_VK_LBUTTON = 0x01,
  PLAT_VK_RBUTTON = 0x02,
  PLAT_VK_SHIFT = 0x10,
  PLAT_VK_CONTROL = 0x11,
  PLAT_VK_ESCAPE = 0x1b,
  PLAT_VK_SPACE = 0x20,
  PLAT_VK_LEFT = 0x25,
  PLAT_VK_UP = 0x26,
  PLAT_VK_RIGHT = 0x27,
  PLAT_VK_DOWN = 0x28,
  PLAT_VK_1 = 0x31,
  PLAT_VK_2 = 0x32,
  PLAT_VK_3 = 0x33,
  PLAT_VK_4 = 0x34,
  PLAT_VK_5 = 0x35,
  PLAT_VK_C = 0x43,
  PLAT_VK_F = 0x46,
  PLAT_VK_I = 0x49,
  PLAT_VK_K = 0x4b,
  PLAT_VK_M = 0x4d,
  PLAT_VK_P = 0x50,
  PLAT_VK_U = 0x55,
  PLAT_VK_W = 0x57,
  PLAT_VK_F1 = 0x70,
  PLAT_VK_F2 = 0x71,
  PLAT_VK_F3 = 0x72,
  PLAT_VK_F4 = 0x73,
  PLAT_VK_F11 = 0x7a,
};

// ─── Lifetime ───────────────────────────────────────────────────────────────

// Initialises video, audio and input. Safe to call repeatedly; only the first call does work.
void plat_init();
void plat_shutdown();
bool plat_is_initialized();

// Last error text from the platform library (for log messages).
const char* plat_last_error();

// Whether an on-screen touch overlay (iOS) replaces mouse and keyboard.
bool plat_has_touch_overlay();

// ─── Windows ────────────────────────────────────────────────────────────────

struct PlatWindow;

enum PlatWindowFlags {
  PLAT_WINDOW_BORDERLESS = 1 << 0,
  PLAT_WINDOW_RESIZABLE = 1 << 1,
  PLAT_WINDOW_FULLSCREEN = 1 << 2,
};

const int PLAT_POS_CENTERED = -0x7fffffff;

// The first window created becomes the main window (cursor mapping and presentation use it).
PlatWindow* plat_window_create(const char* title, int x, int y, int width, int height, int flags);
void plat_window_destroy(PlatWindow* window);
void plat_window_show(PlatWindow* window);
void plat_window_hide(PlatWindow* window);
void plat_window_raise(PlatWindow* window);
void plat_window_minimize(PlatWindow* window);
void plat_window_restore(PlatWindow* window);
void plat_window_set_grab(PlatWindow* window, bool grab);
void plat_window_set_size(PlatWindow* window, int width, int height);
bool plat_window_is_fullscreen(PlatWindow* window);
const char* plat_window_title(PlatWindow* window);

// Size of the primary display's current mode; false if unknown.
bool plat_display_size(int* width, int* height);

// ─── Cursor ─────────────────────────────────────────────────────────────────

enum PlatCursor {
  PLAT_CURSOR_DEFAULT,
  PLAT_CURSOR_WAIT,
  PLAT_CURSOR_CROSSHAIR,
  PLAT_CURSOR_POINTER,
};

void plat_cursor_show(bool show);
void plat_cursor_set(PlatCursor cursor);

// Cursor (or game touch) position in the 640x480 game area.
void plat_cursor_pos(int* x, int* y);

// ─── Input ──────────────────────────────────────────────────────────────────

// Lets pending events reach the touch overlay; events it does not consume are kept for
// plat_poll_event.
void plat_pump_events();

// Current state of a PlatKey: keyboard, mouse buttons and touch overlay.
bool plat_key_down(int vk);

enum PlatEventType {
  PLAT_EVENT_OTHER,
  PLAT_EVENT_QUIT,
  PLAT_EVENT_KEY_DOWN,
  PLAT_EVENT_KEY_UP,
  PLAT_EVENT_MOUSE_DOWN,
  PLAT_EVENT_MOUSE_UP,
  PLAT_EVENT_MOUSE_MOTION,
};

const int PLAT_MOUSE_LEFT = 1;

struct PlatEvent {
  PlatEventType type;
  int key;    // platform key code (key events)
  int button; // PLAT_MOUSE_LEFT, ... (button events)
  float x;    // window coordinates (mouse events)
  float y;
};

enum PlatPollResult {
  PLAT_POLL_EMPTY,    // no event pending
  PLAT_POLL_CONSUMED, // an event was taken by the touch overlay
  PLAT_POLL_EVENT,    // *event is filled in
};

// remove=false leaves a deferred (touch overlay) event in place, like PeekMessage without PM_REMOVE.
PlatPollResult plat_poll_event(PlatEvent* event, bool remove);

// Blocks until an event arrives (overlay is bypassed, like the original GetMessage path).
bool plat_wait_event(PlatEvent* event);

// ─── Frames ─────────────────────────────────────────────────────────────────

struct PlatTexture;

// A streaming RGB565 texture on the window's renderer (created on first use).
PlatTexture* plat_texture_create(PlatWindow* window, int width, int height);
void plat_texture_destroy(PlatTexture* texture);

// Uploads the pixels and presents them letterboxed in the main window (plus the touch overlay).
void plat_present(PlatTexture* texture, const void* pixels, int pitch);

// ─── Audio ──────────────────────────────────────────────────────────────────

// Called on the audio thread with the platform's audio lock held: add `frames` stereo
// float samples (interleaved, -1..1) into `stereo`, which arrives zeroed.
typedef void (*PlatMixFn)(float* stereo, int frames);

void plat_audio_set_mixer(PlatMixFn mixer);
int plat_audio_rate();
void plat_audio_lock();
void plat_audio_unlock();

// ─── Time ───────────────────────────────────────────────────────────────────

uint32_t plat_ticks_ms();
void plat_sleep_ms(uint32_t ms);

// ─── Dialogs ────────────────────────────────────────────────────────────────

enum PlatMessageKind {
  PLAT_MESSAGE_NONE,
  PLAT_MESSAGE_ERROR,
  PLAT_MESSAGE_WARNING,
  PLAT_MESSAGE_INFORMATION,
};

enum PlatButtonFlags {
  PLAT_BUTTON_RETURN_DEFAULT = 1 << 0,
  PLAT_BUTTON_ESCAPE_DEFAULT = 1 << 1,
};

struct PlatButton {
  int flags;
  int id;
  const char* text;
};

// Returns the id of the chosen button (0 if the box could not be shown).
int plat_message_box(PlatWindow* parent, PlatMessageKind kind, const char* title, const char* text,
                     const PlatButton* buttons, int buttonCount);

// ─── Paths ──────────────────────────────────────────────────────────────────

// Directory of the executable / app bundle resources, with a trailing separator ("" if unknown).
const char* plat_base_path();

// Writable per-user directory for this game, with a trailing separator; false on failure.
bool plat_pref_path(const char* org, const char* app, std::string* path);

// The user's Documents folder, with a trailing separator; false if there is none.
bool plat_documents_path(std::string* path);

#endif
