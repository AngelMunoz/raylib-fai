# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the versions
follow [Semantic Versioning](https://semver.org/spec/v2.0.0.html). raylib's own
version is `Raylib.version`, generated from the header this package is built
against.

## [Unreleased]

Everything below is the first release, `0.1.0`, not tagged yet.

### Added

- `Raylib.Graphics`, a capability for `fai 0.1.0` over raylib 6.2: 386
  functions as 442 generated methods and 24 hand-written helpers (466
  capability methods), the window, monitor, timing, drawing, input, gesture,
  shape, text, texture, image, audio and shader functions a 2D program needs.
- Fourteen typed enumerations (`Key`, `MouseButton`, `LogType`, `BlendMode`,
  `PixelFormat`, `ShaderLocation`, …) and two flag sets (`Config`,
  `Gesture`), generated from `raylib.h`, and the 26 named colors of the
  header.
- The record types `Vector2`, `Rectangle`, `Camera2d`, `Matrix`, `Shader`,
  `Texture`, `Image`, `RenderTexture`, `NPatchInfo`, `GlyphInfo`, `Font`,
  `Wave`, `AudioStream`, `Sound` and `Music`. A function that returns
  several things returns one record: `loadImageAnim`, `checkCollisionLines`.
- 2D shaders: `loadShader`, `loadShaderFromMemory`,
  `loadFragmentShaderFromMemory`, `beginShaderMode`, `endShaderMode`, the
  uniform locations, `setShaderValueMatrix`, `setShaderValueTexture` and the
  typed `setShaderValueFloat`, `setShaderValueVec2`, `setShaderValueVec3`,
  `setShaderValueVec4` and `setShaderValueInt` helpers. `param … Char`
  makes the codepoint parameters of `drawTextCodepoint`, `getGlyphIndex`,
  `getGlyphInfo`, `getGlyphAtlasRec` and `loadFontFromImage` take a `Char`.
  `getCodepointCount`, `isFileDropped` and `getCameraMatrix2D` are bound too.
- Practical 2D helpers: `loadFragmentShader`; `loadFontExUtf8`,
  `drawTextCodepointsUtf8`, `measureTextCodepointsUtf8`;
  `updateTextureFromImage`, `updateTextureRecFromImage`;
  `getDroppedFileCount`, `getDroppedFilePath`, `unloadDroppedFiles`;
  `pointsClear`, `pointsCount`, `pointsPush`, `drawLineStripBuffered`,
  `drawTriangleFanBuffered`, `drawTriangleStripBuffered`,
  `checkCollisionPointPolyBuffered`; `traceLog`; and
  `imageKernelConvolution3x3`. The point buffer takes any number of points,
  the UTF-8 text helpers take a `String`, the texture updates reject a
  mismatched image, and the 3x3 kernel returns one mipmap level.
- raylib's color functions written in Fai with their laws, each with a value
  taken from raylib: `Color.fade`, `Color.tint`, `Color.brightness`,
  `Color.contrast`, `Color.alpha`, `Color.alphaBlend`, `Color.lerp`,
  `Color.toHsv`, `Color.fromHsv`, …
- Pure image functions. raylib frees the data of an image it rewrites, so the
  shim hands it a copy: `imageCrop`, `imageResize`, the `imageDraw*` family
  and the rest return a new image and leave the one given untouched.
- Audio: the device, wave and sound loading, editing and playback, music
  file streaming and raw audio stream control, 55 functions; a wave is copied
  before `waveCrop` or `waveFormat` rewrites it, as an image is.
- Fixed-size variants for the functions that take an array of points or
  images, one method per size: `drawLineStrip3`, `drawTriangleFan5`,
  `drawSplineCatmullRom4`, `checkCollisionPointPoly4`,
  `imageDrawTriangleStrip6`, `setWindowIcons2`, … Thirteen functions as 69
  methods; another size is a line in `tools/overrides.txt`.
- `tools/rltool`, written in Fai: `gen` and `gen --check` write and verify the
  binding from `raylib.h`, `tools/allowlist.txt` and `tools/overrides.txt`;
  `fetch`, `build` and `exe` install the official raylib package, compile the
  shim and build an executable beside it.
- A `[[platform]]` block per target of `fai 0.1.0`, with the raylib 6.2
  package of each pinned by SHA-256.
- The examples `hello-world`, `proofs` (13 checks of every crossing shape) and
  `gallery` (289 checks over every bound function an unattended run can call,
  the audio ones skipped when no device opens, including a compiled GLSL 330
  shader drawn with every typed uniform, the UTF-8 font and text helpers, the
  two texture updates, the dropped-file reader, the 12-point buffer,
  `traceLog` and the 3x3 kernel).
- The MIT License for the package's own sources, the generated binding, the
  shim and the tool (`LICENSE`). The vendored raylib header keeps its zlib
  license and the example font its OFL.

### Known limits

- Verified on Windows on ARM64 only, on both run paths. The packages of x64
  Windows, macOS and Linux are checked and pinned; their builds await a run
  on those systems.
- The FFI of `fai 0.1.0` carries no buffer, no pointer and no callback: the
  functions that need one are not bound (README.md, "Not bound"). The
  hand-written extras cover the practical cases where an `Image`, a UTF-8
  `String` or a C-side buffer can stand in for a raw buffer.
- `imageDrawTextPro` draws nothing: raylib 6.2 leaves it a `TODO`.
- A Fai program cannot set an exit code: the tool and the examples report
  failure in their last output line.
