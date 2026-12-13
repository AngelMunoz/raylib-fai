// The hand-written half of the native shim between Fai's marshalled C ABI and
// raylib. The generated half, shim/raylib_fai_shim_gen.c, includes this file
// and holds one export per bound function, the struct builders and the result
// slots. The conventions, and the rules for adding a function, are in SPEC.md
// ("Native layer").
//
//  * An export is named `fai_rl_` plus the raylib function in snake case.
//  * raylib's `int`, `unsigned int` and `bool` results are widened to `int64_t`.
//  * `float` parameters arrive as `double` and are narrowed at the call.
//  * A `Color` is one `int64_t`, `0xRRGGBBAA` (the layout of raylib's `ColorToInt`).
#ifndef RAYLIB_FAI_SHIM_H
#define RAYLIB_FAI_SHIM_H
#if defined(_MSC_VER)
#define _CRT_SECURE_NO_WARNINGS
#endif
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

// Packs `color` back into the `int64_t` a Fai color is.
static int64_t fai_rl_packed(Color color) {
  return ((int64_t)color.r << 24) | ((int64_t)color.g << 16) | ((int64_t)color.b << 8) | (int64_t)color.a;
}

#endif
