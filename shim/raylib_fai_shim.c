// The native shim between Fai's marshalled C ABI and raylib.
//
// A user `foreign` in Fai calls a plain C function whose arguments and result are
// `int64_t` (Fai `Int` and `Bool`), `double` (Fai `Float`), a borrowed
// `(const char *ptr, int64_t len)` pair (a Fai `String` argument, not NUL
// terminated), or nothing (`Unit`). Everything raylib needs beyond that is
// adapted here. The conventions, and the rules for adding a function, are in
// SPEC.md ("Native layer").
//
//  * An export is named `fai_rl_` plus the raylib function in snake case.
//  * raylib's `int`, `unsigned int` and `bool` results are widened to `int64_t`.
//  * `float` parameters arrive as `double` and are narrowed at the call.
//  * A `Color` is one `int64_t`, `0xRRGGBBAA` (the layout of raylib's `ColorToInt`).
//  * Structs passed by value are flattened to scalars, in field order.
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"

#if defined(_WIN32)
#define FAI_RL_EXPORT __declspec(dllexport)
#else
#define FAI_RL_EXPORT __attribute__((visibility("default")))
#endif

// --- Strings -------------------------------------------------------------
//
// raylib takes NUL-terminated C strings; Fai lends a `(ptr, len)` pair whose
// bytes may contain NULs and do not end in one. Every string parameter is
// copied into a NUL-terminated buffer for the duration of the call. Text with
// an embedded NUL is cut at the NUL, as for any C string API.

#define FAI_RL_STACK_TEXT 1024

typedef struct {
  char stack[FAI_RL_STACK_TEXT];
  char *text;
} fai_rl_text;

// Initializes `t` in the caller's frame. `t->text` points into `t->stack` for a
// short string, so the struct must never be returned by value or copied: the
// pointer would dangle and `fai_rl_text_free` would free a stack address.
static void fai_rl_text_init(fai_rl_text *t, const char *ptr, int64_t len) {
  size_t n = (len > 0 && ptr) ? (size_t)len : 0;
  t->text = (n < FAI_RL_STACK_TEXT) ? t->stack : (char *)malloc(n + 1);
  if (t->text) {
    if (n > 0) memcpy(t->text, ptr, n);
    t->text[n] = '\0';
  }
}

static void fai_rl_text_free(fai_rl_text *t) {
  if (t->text && t->text != t->stack) free(t->text);
  t->text = 0;
}

// --- Colors --------------------------------------------------------------

static Color fai_rl_color(int64_t rgba) {
  Color c;
  c.r = (unsigned char)((rgba >> 24) & 0xFF);
  c.g = (unsigned char)((rgba >> 16) & 0xFF);
  c.b = (unsigned char)((rgba >> 8) & 0xFF);
  c.a = (unsigned char)(rgba & 0xFF);
  return c;
}

// --- Core: window --------------------------------------------------------

FAI_RL_EXPORT void fai_rl_init_window(int64_t width, int64_t height, const char *title, int64_t title_len) {
  fai_rl_text t;
  fai_rl_text_init(&t, title, title_len);
  InitWindow((int)width, (int)height, t.text ? t.text : "");
  fai_rl_text_free(&t);
}

FAI_RL_EXPORT int64_t fai_rl_window_should_close(void) { return WindowShouldClose() ? 1 : 0; }

FAI_RL_EXPORT void fai_rl_close_window(void) { CloseWindow(); }

FAI_RL_EXPORT void fai_rl_set_trace_log_level(int64_t level) { SetTraceLogLevel((int)level); }

// --- Core: drawing and timing --------------------------------------------

FAI_RL_EXPORT void fai_rl_begin_drawing(void) { BeginDrawing(); }

FAI_RL_EXPORT void fai_rl_end_drawing(void) { EndDrawing(); }

FAI_RL_EXPORT void fai_rl_set_target_fps(int64_t fps) { SetTargetFPS((int)fps); }

FAI_RL_EXPORT int64_t fai_rl_get_fps(void) { return (int64_t)GetFPS(); }

FAI_RL_EXPORT double fai_rl_get_frame_time(void) { return (double)GetFrameTime(); }

// --- Core: input ---------------------------------------------------------

FAI_RL_EXPORT int64_t fai_rl_is_key_pressed(int64_t key) { return IsKeyPressed((KeyboardKey)key) ? 1 : 0; }

FAI_RL_EXPORT void fai_rl_set_exit_key(int64_t key) { SetExitKey((KeyboardKey)key); }

// --- Shapes --------------------------------------------------------------

FAI_RL_EXPORT void fai_rl_clear_background(int64_t rgba) { ClearBackground(fai_rl_color(rgba)); }

FAI_RL_EXPORT void fai_rl_draw_rectangle(int64_t x, int64_t y, int64_t width, int64_t height, int64_t rgba) {
  DrawRectangle((int)x, (int)y, (int)width, (int)height, fai_rl_color(rgba));
}

// --- Text ----------------------------------------------------------------

FAI_RL_EXPORT void fai_rl_draw_text(const char *text, int64_t len, int64_t x, int64_t y, int64_t size, int64_t rgba) {
  fai_rl_text t;
  fai_rl_text_init(&t, text, len);
  DrawText(t.text ? t.text : "", (int)x, (int)y, (int)size, fai_rl_color(rgba));
  fai_rl_text_free(&t);
}
