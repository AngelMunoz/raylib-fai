// The hand-written extras of the shim, included at the end of
// shim/raylib_fai_shim_gen.c so they see its builders, result slots and the
// string helpers of raylib_fai_shim.h. They cover what a generated export
// cannot: a value whose C type the shader uniform chooses, raylib's NULL
// vertex shader for a fragment-only shader, a UTF-8 codepoint list, a texture
// update from an image, the dropped-file list, a growing point buffer, a
// non-variadic trace log and a 3x3 convolution kernel. SPEC.md 9.3 has the
// rules.

#include <limits.h>

// Set a float uniform through raylib's SetShaderValue.
FAI_RL_EXPORT void fai_rl_set_shader_value_float(int64_t shader_id, int64_t shader_locs, int64_t loc_index, double value) {
  float v = (float)value;
  SetShaderValue(fai_rl_shader(shader_id, shader_locs), (int)loc_index, &v, SHADER_UNIFORM_FLOAT);
}

// Set a vec2 uniform through raylib's SetShaderValue.
FAI_RL_EXPORT void fai_rl_set_shader_value_vec2(int64_t shader_id, int64_t shader_locs, int64_t loc_index, double x, double y) {
  float v[2] = { (float)x, (float)y };
  SetShaderValue(fai_rl_shader(shader_id, shader_locs), (int)loc_index, v, SHADER_UNIFORM_VEC2);
}

// Set a vec3 uniform through raylib's SetShaderValue.
FAI_RL_EXPORT void fai_rl_set_shader_value_vec3(int64_t shader_id, int64_t shader_locs, int64_t loc_index, double x, double y, double z) {
  float v[3] = { (float)x, (float)y, (float)z };
  SetShaderValue(fai_rl_shader(shader_id, shader_locs), (int)loc_index, v, SHADER_UNIFORM_VEC3);
}

// Set a vec4 uniform through raylib's SetShaderValue.
FAI_RL_EXPORT void fai_rl_set_shader_value_vec4(int64_t shader_id, int64_t shader_locs, int64_t loc_index, double x, double y, double z, double w) {
  float v[4] = { (float)x, (float)y, (float)z, (float)w };
  SetShaderValue(fai_rl_shader(shader_id, shader_locs), (int)loc_index, v, SHADER_UNIFORM_VEC4);
}

// Set an int uniform through raylib's SetShaderValue.
FAI_RL_EXPORT void fai_rl_set_shader_value_int(int64_t shader_id, int64_t shader_locs, int64_t loc_index, int64_t value) {
  int v = (int)value;
  SetShaderValue(fai_rl_shader(shader_id, shader_locs), (int)loc_index, &v, SHADER_UNIFORM_INT);
}

// Load a fragment shader with raylib's default vertex shader: raylib reads NULL
// as "use the default", while an empty string is compiled and fails.
FAI_RL_EXPORT void fai_rl_load_fragment_shader_from_memory(const char *fs_code, int64_t fs_code_len) {
  fai_rl_text t;
  fai_rl_text_init(&t, fs_code, fs_code_len);
  fai_rl_last_Shader = LoadShaderFromMemory(NULL, (fs_code_len > 0) ? t.text : NULL);
  fai_rl_text_free(&t);
}

// Load a fragment shader file with raylib's default vertex shader.
FAI_RL_EXPORT void fai_rl_load_fragment_shader(const char *fs_file_name, int64_t fs_file_name_len) {
  fai_rl_text t;
  fai_rl_text_init(&t, fs_file_name, fs_file_name_len);
  fai_rl_last_Shader = LoadShader(NULL, (fs_file_name_len > 0) ? t.text : NULL);
  fai_rl_text_free(&t);
}

// Load a font from a file with the codepoints of a UTF-8 string. raylib reads
// 95 glyphs when the codepoint count is zero, even from a non-NULL empty
// array, so an empty text passes NULL and 0: LoadFontEx then loads its
// default set, and LoadFontData never indexes an array of zero ints.
FAI_RL_EXPORT void fai_rl_load_font_ex_utf8(const char *file_name, int64_t file_name_len, int64_t font_size, const char *codepoints_text, int64_t codepoints_text_len) {
  fai_rl_text t;
  fai_rl_text t2;
  fai_rl_text_init(&t, file_name, file_name_len);
  fai_rl_text_init(&t2, codepoints_text, codepoints_text_len);

  int count = 0;
  int *codepoints = NULL;
  if ((codepoints_text_len > 0) && t2.text && (t2.text[0] != '\0')) {
    codepoints = LoadCodepoints(t2.text, &count);
  }

  fai_rl_last_Font = LoadFontEx(t.text ? t.text : "", (int)font_size, (count > 0) ? codepoints : NULL, (count > 0) ? count : 0);

  if (codepoints) UnloadCodepoints(codepoints);
  fai_rl_text_free(&t2);
  fai_rl_text_free(&t);
}

// Draw a UTF-8 string's codepoints with raylib's DrawTextCodepoints.
// DrawTextCodepoints indexes font.glyphs and font.recs without checking
// IsFontValid, so an unloaded font returns before touching them.
FAI_RL_EXPORT void fai_rl_draw_text_codepoints_utf8(int64_t font_baseSize, int64_t font_glyphCount, int64_t font_glyphPadding, int64_t font_texture_id, int64_t font_texture_width, int64_t font_texture_height, int64_t font_texture_mipmaps, int64_t font_texture_format, int64_t font_recs, int64_t font_glyphs, const char *text, int64_t text_len, double position_x, double position_y, double font_size, double spacing, int64_t tint) {
  Font font = fai_rl_font(font_baseSize, font_glyphCount, font_glyphPadding, font_texture_id, font_texture_width, font_texture_height, font_texture_mipmaps, font_texture_format, font_recs, font_glyphs);
  if (!IsFontValid(font)) return;

  fai_rl_text t;
  fai_rl_text_init(&t, text, text_len);

  if ((text_len > 0) && t.text && (t.text[0] != '\0')) {
    int count = 0;
    int *codepoints = LoadCodepoints(t.text, &count);
    if (codepoints && (count > 0)) {
      DrawTextCodepoints(font, codepoints, count, fai_rl_vector2(position_x, position_y), (float)font_size, (float)spacing, fai_rl_color(tint));
    }
    if (codepoints) UnloadCodepoints(codepoints);
  }

  fai_rl_text_free(&t);
}

// Measure a UTF-8 string's codepoints with raylib's MeasureTextCodepoints.
// MeasureTextCodepoints checks only font.texture.id, so IsFontValid guards
// font.glyphs, font.recs and font.baseSize first.
FAI_RL_EXPORT void fai_rl_measure_text_codepoints_utf8(int64_t font_baseSize, int64_t font_glyphCount, int64_t font_glyphPadding, int64_t font_texture_id, int64_t font_texture_width, int64_t font_texture_height, int64_t font_texture_mipmaps, int64_t font_texture_format, int64_t font_recs, int64_t font_glyphs, const char *text, int64_t text_len, double font_size, double spacing) {
  Font font = fai_rl_font(font_baseSize, font_glyphCount, font_glyphPadding, font_texture_id, font_texture_width, font_texture_height, font_texture_mipmaps, font_texture_format, font_recs, font_glyphs);
  fai_rl_last_Vector2 = fai_rl_vector2(0.0, 0.0);
  if (!IsFontValid(font)) return;

  fai_rl_text t;
  fai_rl_text_init(&t, text, text_len);

  if ((text_len > 0) && t.text && (t.text[0] != '\0')) {
    int count = 0;
    int *codepoints = LoadCodepoints(t.text, &count);
    if (codepoints && (count > 0)) {
      fai_rl_last_Vector2 = MeasureTextCodepoints(font, codepoints, count, (float)font_size, (float)spacing);
    }
    if (codepoints) UnloadCodepoints(codepoints);
  }

  fai_rl_text_free(&t);
}

// Update a whole GPU texture from an image, when both are valid, uncompressed,
// and match in size and format. Returns 1 when raylib was called, 0 when the
// texture or image was rejected.
FAI_RL_EXPORT int64_t fai_rl_update_texture_from_image(int64_t texture_id, int64_t texture_width, int64_t texture_height, int64_t texture_mipmaps, int64_t texture_format, int64_t image_data, int64_t image_width, int64_t image_height, int64_t image_mipmaps, int64_t image_format) {
  if ((texture_id <= 0) || (texture_id > UINT_MAX) || (texture_width <= 0) || (texture_width > INT_MAX) || (texture_height <= 0) || (texture_height > INT_MAX) || (texture_mipmaps <= 0) || (texture_mipmaps > INT_MAX) || (texture_format < PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) || (texture_format >= PIXELFORMAT_COMPRESSED_DXT1_RGB) || (image_data == 0) || (image_mipmaps <= 0) || (image_mipmaps > INT_MAX) || (image_format != texture_format) || (image_width != texture_width) || (image_height != texture_height)) return 0;

  UpdateTexture(fai_rl_texture(texture_id, texture_width, texture_height, texture_mipmaps, texture_format), (const void *)(uintptr_t)image_data);
  return 1;
}

// Update a GPU texture rectangle from an image, when both are valid and
// uncompressed, the image matches the rectangle's size and format, and the
// rectangle lies inside the texture. OpenGL reads the image with a tightly
// packed row stride of the rectangle's width, so the image must be exactly the
// rectangle's size. Returns 1 when raylib was called, 0 when rejected.
FAI_RL_EXPORT int64_t fai_rl_update_texture_rec_from_image(int64_t texture_id, int64_t texture_width, int64_t texture_height, int64_t texture_mipmaps, int64_t texture_format, double rec_x, double rec_y, double rec_width, double rec_height, int64_t image_data, int64_t image_width, int64_t image_height, int64_t image_mipmaps, int64_t image_format) {
  if ((texture_id <= 0) || (texture_id > UINT_MAX) || (texture_width <= 0) || (texture_width > INT_MAX) || (texture_height <= 0) || (texture_height > INT_MAX) || (texture_mipmaps <= 0) || (texture_mipmaps > INT_MAX) || (texture_format < PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) || (texture_format >= PIXELFORMAT_COMPRESSED_DXT1_RGB) || (image_data == 0) || (image_mipmaps <= 0) || (image_mipmaps > INT_MAX) || (image_format != texture_format)) return 0;

  // A float outside int's range is undefined on the cast; reject it first.
  if (!(rec_x >= 0.0 && rec_x <= 2147483647.0) || !(rec_y >= 0.0 && rec_y <= 2147483647.0) || !(rec_width > 0.0 && rec_width <= 2147483647.0) || !(rec_height > 0.0 && rec_height <= 2147483647.0)) return 0;

  int rx = (int)rec_x;
  int ry = (int)rec_y;
  int rw = (int)rec_width;
  int rh = (int)rec_height;

  if ((rw <= 0) || (rh <= 0) || (rx >= texture_width) || (ry >= texture_height) || (((int64_t)rx + rw) > texture_width) || (((int64_t)ry + rh) > texture_height) || (image_width != rw) || (image_height != rh)) return 0;

  UpdateTextureRec(fai_rl_texture(texture_id, texture_width, texture_height, texture_mipmaps, texture_format), fai_rl_rectangle((double)rx, (double)ry, (double)rw, (double)rh), (const void *)(uintptr_t)image_data);
  return 1;
}

// The dropped-file count of raylib's current list.
FAI_RL_EXPORT int64_t fai_rl_get_dropped_file_count(void) {
  FilePathList files = LoadDroppedFiles();
  return (int64_t)files.count;
}

// Whether `text` is well-formed UTF-8: a Fai String cannot hold anything else.
static int fai_rl_is_utf8(const char *text) {
  const unsigned char *p = (const unsigned char *)text;
  while (*p) {
    int extra = 0;
    unsigned int codepoint = 0;

    if (*p < 0x80) {
      p++;
      continue;
    } else if ((*p & 0xE0) == 0xC0) {
      extra = 1;
      codepoint = *p & 0x1F;
      if (codepoint < 2) return 0;
    } else if ((*p & 0xF0) == 0xE0) {
      extra = 2;
      codepoint = *p & 0x0F;
    } else if ((*p & 0xF8) == 0xF0) {
      extra = 3;
      codepoint = *p & 0x07;
      if (codepoint > 4) return 0;
    } else return 0;

    p++;
    for (int i = 0; i < extra; i++) {
      if ((*p & 0xC0) != 0x80) return 0;
      codepoint = (codepoint << 6) | (*p & 0x3F);
      p++;
    }

    if ((extra == 2) && (codepoint < 0x800)) return 0;
    if ((extra == 3) && (codepoint < 0x10000)) return 0;
    if ((codepoint >= 0xD800) && (codepoint <= 0xDFFF)) return 0;
    if (codepoint > 0x10FFFF) return 0;
  }
  return 1;
}

// One dropped file path by index: "" for an index outside the list, and "" for
// a path that is not valid UTF-8. raylib keeps the list until
// UnloadDroppedFiles, so the returned pointer stays valid for the call.
FAI_RL_EXPORT const char *fai_rl_get_dropped_file_path(int64_t index, int64_t *out_len) {
  FilePathList files = LoadDroppedFiles();

  if ((index < 0) || ((uint64_t)index >= (uint64_t)files.count) || !files.paths || !files.paths[index]) {
    *out_len = 0;
    return "";
  }

  if (!fai_rl_is_utf8(files.paths[index])) {
    *out_len = 0;
    return "";
  }

  *out_len = (int64_t)strlen(files.paths[index]);
  return files.paths[index];
}

// Free raylib's current dropped-file list.
FAI_RL_EXPORT void fai_rl_unload_dropped_files(void) {
  FilePathList files = LoadDroppedFiles();
  if (files.count > 0) UnloadDroppedFiles(files);
}

// The dynamic 2D point buffer: a caller pushes any number of points, then
// draws or tests them, then clears the length. It is not freed, like raylib's
// own globals; it grows to the largest count a program ever pushed.
static Vector2 *fai_rl_points = NULL;
static int fai_rl_points_len = 0;
static int fai_rl_points_cap = 0;

// Empty the buffer without freeing its storage.
FAI_RL_EXPORT void fai_rl_points_clear(void) {
  fai_rl_points_len = 0;
}

// The number of points in the buffer.
FAI_RL_EXPORT int64_t fai_rl_points_count(void) {
  return (int64_t)fai_rl_points_len;
}

// Append one point, growing the buffer from 64 points and doubling it. A failed
// reallocation keeps the old buffer and drops this point.
FAI_RL_EXPORT void fai_rl_points_push(double x, double y) {
  if (fai_rl_points_len == fai_rl_points_cap) {
    if (fai_rl_points_cap > (INT_MAX / 2)) return;
    int cap = (fai_rl_points_cap == 0) ? 64 : (fai_rl_points_cap * 2);
    Vector2 *grown = (Vector2 *)realloc(fai_rl_points, (size_t)cap * sizeof(Vector2));
    if (!grown) return;
    fai_rl_points = grown;
    fai_rl_points_cap = cap;
  }

  fai_rl_points[fai_rl_points_len].x = (float)x;
  fai_rl_points[fai_rl_points_len].y = (float)y;
  fai_rl_points_len++;
}

// Draw the buffer as a line strip.
FAI_RL_EXPORT void fai_rl_draw_line_strip_buffered(int64_t color) {
  if (fai_rl_points_len >= 2) DrawLineStrip(fai_rl_points, fai_rl_points_len, fai_rl_color(color));
}

// Draw the buffer as a triangle fan.
FAI_RL_EXPORT void fai_rl_draw_triangle_fan_buffered(int64_t color) {
  if (fai_rl_points_len >= 3) DrawTriangleFan(fai_rl_points, fai_rl_points_len, fai_rl_color(color));
}

// Draw the buffer as a triangle strip.
FAI_RL_EXPORT void fai_rl_draw_triangle_strip_buffered(int64_t color) {
  if (fai_rl_points_len >= 3) DrawTriangleStrip(fai_rl_points, fai_rl_points_len, fai_rl_color(color));
}

// Test one point against the buffer as a polygon.
FAI_RL_EXPORT int64_t fai_rl_check_collision_point_poly_buffered(double x, double y) {
  if (fai_rl_points_len < 3) return 0;
  return CheckCollisionPointPoly(fai_rl_vector2(x, y), fai_rl_points, fai_rl_points_len) ? 1 : 0;
}

// Write a trace log message: `text` is the message, never the format string,
// so a '%' in it is printed instead of read as a format directive.
FAI_RL_EXPORT void fai_rl_trace_log(int64_t log_level, const char *text, int64_t text_len) {
  fai_rl_text t;
  fai_rl_text_init(&t, text, text_len);
  TraceLog((int)log_level, "%s", t.text ? t.text : "");
  fai_rl_text_free(&t);
}

// Apply a 3x3 kernel to a copy of an image. raylib's ImageKernelConvolution
// frees the data and calls ImageFormat without resetting the mipmap count, so
// the copy is marked as one level before and after the call: the result holds
// one level, and the image given stays valid.
FAI_RL_EXPORT void fai_rl_image_kernel_convolution_3x3(int64_t image_data, int64_t image_width, int64_t image_height, int64_t image_mipmaps, int64_t image_format, double k00, double k01, double k02, double k10, double k11, double k12, double k20, double k21, double k22) {
  Image image = fai_rl_image(image_data, image_width, image_height, image_mipmaps, image_format);
  image = fai_rl_copy_image(image);

  if (image.data) {
    if (image.mipmaps > 1) image.mipmaps = 1;
    float kernel[9] = { (float)k00, (float)k01, (float)k02, (float)k10, (float)k11, (float)k12, (float)k20, (float)k21, (float)k22 };
    ImageKernelConvolution(&image, kernel, 9);
    if (image.mipmaps > 1) image.mipmaps = 1;
  }

  fai_rl_last_Image = image;
}
