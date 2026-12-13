// The hand-written extras of the shim, included at the end of
// shim/raylib_fai_shim_gen.c so they see its builders, result slots and the
// string helpers of raylib_fai_shim.h. They cover what a generated export
// cannot: a value whose C type the shader uniform chooses, and raylib's NULL
// vertex shader for a fragment-only shader. SPEC.md 9.3 has the rules.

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
