# API Reference

`raylib-fai` exposes raylib 6.2's 2D, audio, and shader surface through the `Raylib.Graphics` capability, alongside pure Fai modules for records, colors, enumerations, and flag sets.

To inspect exact signatures with the Fai compiler from inside a checkout, run:

```sh
fai query -C . api Raylib
fai query -C . api Color
```

---

## 1. Capability and version (`Raylib`)

| Symbol | Type | Notes |
|---|---|---|
| `Raylib.version` | `String` | `"6.2"` |
| `Raylib.Graphics` | `interface` | Effectful capability containing every bound raylib function and extra helper (`{ Raylib.Graphics }`) |
| `Raylib.native` | `Raylib.Graphics` | Native instance backed by `raylib_fai_shim` |

---

## 2. Pure math & resource record modules

Each struct module exports its record type; resource records also export `isValid` and `invalid` (a zeroed record).

| Module | Type | Fields & helpers |
|---|---|---|
| `Vector2` | `Vector2.Vector2` | `{ x : Float, y : Float }` |
| `Rectangle` | `Rectangle.Rectangle` | `{ x : Float, y : Float, width : Float, height : Float }` |
| `Camera2d` | `Camera2d.Camera2d` | `{ offset : Vector2.Vector2, target : Vector2.Vector2, rotation : Float, zoom : Float }` |
| `Matrix` | `Matrix.Matrix` | `{ m0..m15 : Float }`, `Matrix.unit` (4×4 identity) |
| `NPatchInfo` | `NPatchInfo.NPatchInfo` | `{ source : Rectangle.Rectangle, left : Int, top : Int, right : Int, bottom : Int, layout : Int }` |
| `Image` | `Image.Image` | `{ data : Int, width : Int, height : Int, mipmaps : Int, format : Int }`, `isValid`, `invalid` |
| `Texture` | `Texture.Texture` | `{ id : Int, width : Int, height : Int, mipmaps : Int, format : Int }`, `isValid`, `invalid` |
| `RenderTexture` | `RenderTexture.RenderTexture` | `{ id : Int, texture : Texture.Texture, depth : Texture.Texture }`, `isValid`, `invalid` |
| `Font` | `Font.Font` | `{ baseSize : Int, glyphCount : Int, glyphPadding : Int, texture : Texture.Texture, recs : Int, glyphs : Int }`, `isValid`, `invalid` |
| `GlyphInfo` | `GlyphInfo.GlyphInfo` | `{ value : Int, offsetX : Int, offsetY : Int, advanceX : Int, image : Image.Image }` |
| `Shader` | `Shader.Shader` | `{ id : Int, locs : Int }`, `isValid`, `invalid` |
| `Wave` | `Wave.Wave` | `{ frameCount : Int, sampleRate : Int, sampleSize : Int, channels : Int, data : Int }`, `isValid`, `invalid` |
| `AudioStream` | `AudioStream.AudioStream` | `{ buffer : Int, processor : Int, sampleRate : Int, sampleSize : Int, channels : Int }`, `isValid`, `invalid` |
| `Sound` | `Sound.Sound` | `{ stream : AudioStream.AudioStream, frameCount : Int }`, `isValid`, `invalid` |
| `Music` | `Music.Music` | `{ stream : AudioStream.AudioStream, frameCount : Int, looping : Bool, ctxType : Int, ctxData : Int }`, `isValid`, `invalid` |

---

## 3. Colors (`Color`)

`Color.Color` is an opaque `0xRRGGBBAA` color type. All color operations are pure (no `{ Raylib.Graphics }` effect):

- **Construction / unpacking**: `Color.make r g b a` (clamps `0..255`), `Color.rgba`, `Color.getColor`
- **26 raylib named colors**: `lightgray`, `gray`, `darkgray`, `yellow`, `gold`, `orange`, `pink`, `red`, `maroon`, `green`, `lime`, `darkgreen`, `skyblue`, `blue`, `darkblue`, `purple`, `violet`, `darkpurple`, `beige`, `brown`, `darkbrown`, `white`, `black`, `blank`, `magenta`, `raywhite`
- **Pure color math**: `isEqual`, `fade`, `alpha`, `normalize` / `fromNormalized` (`Color.Normalized`), `toHsv` / `fromHsv` (`Color.Hsv`), `tint`, `brightness`, `contrast`, `alphaBlend`, `lerp`

---

## 4. Enumerations & flag sets

### Enumerations (unions with `toInt` and `fromInt : Int -> Option ...`)

| Module | raylib enum | Example constructors |
|---|---|---|
| `Key` | `KeyboardKey` | `Key.Escape`, `Key.Space`, `Key.One`, `Key.Left`, `Key.Right` |
| `MouseButton` | `MouseButton` | `MouseButton.Left`, `MouseButton.Right`, `MouseButton.Middle` |
| `GamepadButton` | `GamepadButton` | `GamepadButton.RightFaceDown`, ... |
| `GamepadAxis` | `GamepadAxis` | `GamepadAxis.LeftX`, `GamepadAxis.LeftY`, ... |
| `LogType` | `TraceLogLevel` | `LogType.LogNone`, `LogType.Info`, `LogType.Warning`, `LogType.Error` |
| `BlendMode` | `BlendMode` | `BlendMode.Alpha`, `BlendMode.Additive`, ... |
| `MouseCursor` | `MouseCursor` | `MouseCursor.Default`, `MouseCursor.PointingHand`, ... |
| `PixelFormat` | `PixelFormat` | `PixelFormat.UncompressedR8G8B8A8`, ... |
| `TextureFilter` | `TextureFilter` | `TextureFilter.Point`, `TextureFilter.Bilinear`, ... |
| `TextureWrap` | `TextureWrap` | `TextureWrap.Repeat`, `TextureWrap.Clamp`, ... |
| `NPatchLayout` | `NPatchLayout` | `NPatchLayout.NinePatch`, ... |
| `ShaderLocation` | `ShaderLocationIndex` | `ShaderLocation.VertexPosition`, ... |
| `ShaderUniformType` | `ShaderUniformDataType` | `ShaderUniformType.Float`, `ShaderUniformType.Vec4`, ... |
| `ShaderAttributeType` | `ShaderAttributeDataType` | `ShaderAttributeType.Float`, ... |

### Flag sets (opaque `Flags` with `none`, `combine`, `all`, `contains`, `toInt`)

- **`Config`**: `windowResizable`, `vsyncHint`, `fullscreenMode`, `windowUndecorated`, `windowHidden`, `windowMinimized`, `windowMaximized`, `windowUnfocused`, `windowTopmost`, `windowAlwaysRun`, `windowTransparent`, `windowHighdpi`, `windowMousePassthrough`, `borderlessWindowedMode`, `msaa4xHint`, `interlacedHint`
- **`Gesture`**: `none`, `tap`, `doubleTap`, `hold`, `drag`, `swipeRight`, `swipeLeft`, `swipeUp`, `swipeDown`, `pinchIn`, `pinchOut`

---

## 5. `Raylib.Graphics` surface by area

All bound raylib functions preserve raylib's parameter order in `lowerCamelCase` (e.g. `InitWindow` → `initWindow`, `SetTargetFPS` → `setTargetFps`).

| Area | Typical methods |
|---|---|
| **Window & Monitor** | `initWindow`, `closeWindow`, `windowShouldClose`, `setConfigFlags`, `setWindowState`, `clearWindowState`, `setWindowTitle`, `setWindowSize`, `setWindowIcon`, `setWindowIcons2..4`, `getScreenWidth`, `getScreenHeight`, `getMonitorCount`, `getMonitorName`, `getMonitorPosition`, `setTraceLogLevel`, `setClipboardText`, `getClipboardText`, `isFileDropped` |
| **Drawing & Camera2D** | `beginDrawing`, `endDrawing`, `clearBackground`, `beginMode2D`, `endMode2D`, `beginTextureMode`, `endTextureMode`, `beginBlendMode`, `endBlendMode`, `beginScissorMode`, `endScissorMode`, `getWorldToScreen2D`, `getScreenToWorld2D`, `getCameraMatrix2D` |
| **Timing & Random** | `setTargetFps`, `getFps`, `getFrameTime`, `getTime`, `waitTime`, `setRandomSeed`, `getRandomValue` |
| **Input & Gestures** | `isKeyPressed`, `isKeyDown`, `isKeyReleased`, `isKeyUp`, `getKeyPressed`, `getCharPressed`, `setExitKey`, `isMouseButtonPressed`, `isMouseButtonDown`, `getMousePosition`, `getMouseDelta`, `getMouseWheelMove`, `isGamepadAvailable`, `getGamepadName`, `isGamepadButtonPressed`, `getGamepadAxisMovement`, `setGesturesEnabled`, `isGestureDetected`, `getGestureDetected`, `getGestureDragVector` |
| **Shapes & Collisions** | `drawPixel`, `drawLine`, `drawLineEx`, `drawLineBezier`, `drawRectangle`, `drawRectangleRec`, `drawRectangleRounded`, `drawCircle`, `drawCircleGradient`, `drawEllipse`, `drawRing`, `drawTriangle`, `drawPoly`, `drawLineStrip2..8`, `drawTriangleFan3..8`, `drawTriangleStrip3..8`, `drawSplineLinear2..8`, `checkCollisionRecs`, `checkCollisionCircles`, `checkCollisionPointRec`, `checkCollisionPointPoly3..8`, `checkCollisionLines` |
| **Images & Textures** | `loadImage`, `genImageColor`, `genImageGradientLinear`, `genImageWhiteNoise`, `genImageCellular`, `imageText`, `imageCopy`, `imageCrop`, `imageResize`, `imageFlipVertical`, `imageDrawPixel`, `imageDrawLine`, `imageDrawCircle`, `imageDrawRectangle`, `imageDrawText`, `getImageColor`, `exportImage`, `unloadImage`, `loadTexture`, `loadTextureFromImage`, `loadRenderTexture`, `genTextureMipmaps`, `setTextureFilter`, `setTextureWrap`, `drawTexture`, `drawTexturePro`, `drawTextureNPatch`, `unloadTexture`, `unloadRenderTexture` |
| **Text & Fonts** | `getFontDefault`, `loadFont`, `loadFontEx`, `loadFontFromImage`, `isFontValid`, `unloadFont`, `drawText`, `drawTextEx`, `drawTextPro`, `drawTextCodepoint`, `drawFps`, `measureText`, `measureTextEx`, `getGlyphInfo`, `getGlyphAtlasRec`, `getCodepointCount` |
| **Audio** | `initAudioDevice`, `closeAudioDevice`, `isAudioDeviceReady`, `setMasterVolume`, `loadWave`, `waveCopy`, `waveCrop`, `waveFormat`, `unloadWave`, `loadSound`, `playSound`, `stopSound`, `unloadSound`, `loadMusicStream`, `playMusicStream`, `updateMusicStream`, `stopMusicStream`, `unloadMusicStream`, `loadAudioStream`, `playAudioStream`, `unloadAudioStream` |
| **Shaders** | `loadShader`, `loadShaderFromMemory`, `isShaderValid`, `getShaderLocation`, `getShaderLocationAttrib`, `beginShaderMode`, `endShaderMode`, `setShaderValueMatrix`, `setShaderValueTexture`, `unloadShader` |

---

## 6. Fai-specific helpers & differences from C raylib

### 24 hand-written helpers in `Raylib.Graphics`

These cover raylib APIs whose C signatures require buffers, pointers, or variadic arguments that cannot cross `fai 0.1.0`'s scalar FFI:

- **Fragment-only shaders**: `loadFragmentShader`, `loadFragmentShaderFromMemory` (uses raylib's default vertex shader)
- **Typed shader uniforms**: `setShaderValueFloat`, `setShaderValueInt`, `setShaderValueVec2`, `setShaderValueVec3`, `setShaderValueVec4`
- **UTF-8 fonts & text**: `loadFontExUtf8`, `drawTextCodepointsUtf8`, `measureTextCodepointsUtf8`
- **Texture pixel updates**: `updateTextureFromImage`, `updateTextureRecFromImage`
- **Dropped files**: `getDroppedFileCount`, `getDroppedFilePath`, `unloadDroppedFiles`
- **Dynamic C-side point buffer**: `pointsClear`, `pointsPush`, `pointsCount`, `drawLineStripBuffered`, `drawTriangleFanBuffered`, `drawTriangleStripBuffered`, `checkCollisionPointPolyBuffered`
- **Safe logging & convolution**: `traceLog`, `imageKernelConvolution3x3`

### Differences from C raylib

- **`Option` instead of sentinel `0`**: `getKeyPressed ()`, `getGamepadButtonPressed ()` return `Option Key.Key` / `Option GamepadButton.GamepadButton`; `getCharPressed ()` returns `Option Char`; `getGestureDetected ()` returns `Option Gesture.Flags`.
- **Record results instead of out-pointers**:
  - `checkCollisionLines` returns `Shapes.LineCrossing` (`{ value : Bool, collisionPoint : Vector2.Vector2 }`).
  - `loadImageAnim` returns `Textures.ImageAnim` (`{ image : Image.Image, frames : Int }`).
- **Pure copies for `Image` and `Wave` mutators**: functions that overwrite an `Image` or `Wave` in C operate on a copy in the shim so the input remains valid; remember to unload both.

---

## 7. Not bound / out of scope

The following raylib categories are intentionally excluded or blocked by `fai 0.1.0`'s scalar-only FFI (`Int`, `Float`, `Bool`, `String`, `Unit`):

- **3D & VR** (`Camera3D`, models, meshes, animations, VR stereo) — out of scope for this 2D binding.
- **Raw byte/pixel/sample buffers**: `LoadImageFromMemory`, `ExportImageToMemory`, `GetPixelColor`, `SetPixelColor`, `LoadImageColors`, `LoadImagePalette`, `LoadWaveFromMemory`, `UpdateSound`, `LoadWaveSamples`, `LoadMusicStreamFromMemory`, `UpdateAudioStream`, `SetShaderValue`, `SetShaderValueV`.
- **Callbacks**: `SetTraceLogCallback`, `SetAudioStreamCallback`, `AttachAudioStreamProcessor`, `AttachAudioMixedProcessor`, etc.
- **Codepoint / atlas buffers**: `LoadFontFromMemory`, `LoadFontData`, `GenImageFontAtlas`.
- **C string / memory / file utilities & `TextFormat`**: covered by Fai's `String`, `Int`, `Float`, `Char`, `FileSystem`, `Crypto`, and `CompressionEngine` modules.
- **Raw window handle**: `GetWindowHandle`.
