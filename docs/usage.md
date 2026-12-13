# Usage Guide

`raylib-fai` exposes raylib 6.2 as a Fai capability (`Raylib.Graphics`). Every raylib call is a method on that capability and carries the `{ Raylib.Graphics }` effect in its signature.

This guide covers the conventions, Fai-specific rules, and common 2D workflows. For the full symbol list, see [reference.md](reference.md).

---

## 1. Capability setup and Fai rules

### Runtime record and imports

From another package (`raylib = { path = "../raylib-fai", version = "^0.1.0" }`), import the modules you need and include `Raylib.Graphics` in your runtime record:

```fai
import raylib.Color
import raylib.Key
import raylib.Raylib

public type AppRuntime = { console : Console, raylib : Raylib.Graphics }
let runtime = { console = stdConsole, raylib = Raylib.native }
```

### Always annotate helpers that use `r.raylib`

Fai's method dispatch (`r.raylib.drawRectangle`) is type-directed. Any helper function that receives `r` or `rl : Raylib.Graphics` **must** carry an explicit type signature with its effect row, or compilation fails with `FAI3001` / `FAI5001`:

```fai
drawHud : Raylib.Graphics -> Int -> Unit / { Raylib.Graphics }
let drawHud rl score =
  rl.drawText ("Score: " ++ Int.toString score) 16 16 20 Color.black
```

### Why `let _ = ...` appears on draw calls

Fai is expression-oriented and has no `;` statement separator. Multi-step blocks sequence `Unit`-returning effect calls using `let _ = <expr>`, ending with the final expression of the block:

```fai
let _ = r.raylib.beginDrawing ()
let _ = r.raylib.clearBackground Color.raywhite
let _ = r.raylib.drawRectangle 20 20 120 60 Color.maroon
r.raylib.endDrawing ()
```

`let _ =` sequences execution; it does **not** free memory. Native resources (`Texture`, `Image`, `Font`, `Shader`, `Sound`, `Wave`, `Music`, `AudioStream`, `RenderTexture`) still require explicit `unload*` calls.

### Float literals and thread affinity

- **Write `Float` literals with a decimal point**: write `44.0`, never `44`, when a parameter expects `Float` (no implicit `Int -> Float` conversion).
- **Single-thread constraint**: all raylib calls must execute on the thread that called `initWindow`. Do **not** use `Concurrency` or `Net` in a `raylib-fai` program, as Fai's scheduler may migrate tasks across worker threads.

---

## 2. Window & frame loop

Fai loops via tail-recursive top-level helpers:

```fai
loop : Raylib.Graphics -> Int -> Unit / { Raylib.Graphics }
let loop rl frames =
  if rl.windowShouldClose () then
    rl.closeWindow ()
  else
    let _ = rl.beginDrawing ()
    let _ = rl.clearBackground Color.raywhite
    let _ = rl.drawFps 12 12
    let _ = rl.endDrawing ()
    loop rl (frames + 1)

public main : AppRuntime -> Unit / { Raylib.Graphics }
let main r =
  let _ = r.raylib.setConfigFlags (Config.all [Config.windowResizable, Config.vsyncHint])
  let _ = r.raylib.initWindow 960 540 "My Game"
  let _ = r.raylib.setTargetFps 60
  let _ = r.raylib.setExitKey Key.Escape
  loop r.raylib 0
```

- Window flags live in `Config` (`Config.none`, `Config.combine`, `Config.all`, `Config.contains`).
- To change log verbosity, call `r.raylib.setTraceLogLevel LogType.Warning` (or use `r.raylib.traceLog LogType.Info "message"`, which safely passes raw strings without printf formatting).

---

## 3. Shapes & dynamic point buffer

Basic shapes use Fai records (`Vector2.Vector2`, `Rectangle.Rectangle`) and `Color.Color`:

```fai
let _ = rl.drawRectangle 24 100 180 90 Color.maroon
let _ = rl.drawRectangleRounded { x = 228.0, y = 100.0, width = 180.0, height = 90.0 } 0.4 12 Color.skyblue
let _ = rl.drawCircleV { x = 500.0, y = 145.0 } 44.0 Color.gold
let _ = rl.drawLineEx { x = 24.0, y = 250.0 } { x = 420.0, y = 250.0 } 6.0 Color.darkgreen
```

### Point arrays (fixed variants vs. buffered)

Fai's FFI cannot pass lists across C boundaries directly, so raylib functions that take point arrays are exposed in two ways:

1. **Fixed-size methods** (`2..8` points depending on the function): e.g. `drawLineStrip2`..`drawLineStrip8`, `drawTriangleFan3`..`drawTriangleFan8`, `drawSplineLinear2`..`drawSplineLinear8`, `checkCollisionPointPoly3`..`checkCollisionPointPoly8`.
2. **Dynamic C-side point buffer** for arbitrary point counts:

```fai
let _ = rl.pointsClear ()
let _ = rl.pointsPush { x = 16.0, y = 16.0 }
let _ = rl.pointsPush { x = 16.0, y = 6.0 }
let _ = rl.pointsPush { x = 6.0, y = 26.0 }
let _ = rl.pointsPush { x = 26.0, y = 26.0 }
let inside = rl.checkCollisionPointPolyBuffered { x = 16.0, y = 16.0 }
let _ = rl.drawTriangleFanBuffered Color.skyblue
let _ = rl.drawLineStripBuffered Color.maroon
rl.pointsClear ()
```

*(On raylib's OpenGL renderer, triangle fan vertices wind counterclockwise around the first point; `pointsClear` empties the buffer while keeping its C allocation.)*

---

## 4. Text & UTF-8 fonts

The default font works out of the box:

```fai
let width = rl.measureText "Hello" 24
let _ = rl.drawText "Hello" 24 24 24 Color.black
```

For custom fonts and non-ASCII UTF-8 text, use the UTF-8 helpers (`loadFontExUtf8`, `measureTextCodepointsUtf8`, `drawTextCodepointsUtf8`):

```fai
let sample = "Héllo αβΩ — UTF-8"
let font = rl.loadFontExUtf8 "examples/resources/anonymous_pro_bold.ttf" 28 sample
let size = rl.measureTextCodepointsUtf8 font sample 28.0 1.0
let _ = rl.drawTextCodepointsUtf8 font sample { x = 24.0, y = 236.0 } 28.0 1.0 Color.darkgreen
```

- Pass the characters your UI needs in the `codepointsText` argument of `loadFontExUtf8` (passing `""` loads raylib's default 95 ASCII glyphs).
- Call `rl.unloadFont font` when finished.

---

## 5. Input & 2D Camera

Keyboard, mouse, touch, gamepad, and gesture queries use typed enums and `Option` instead of integer sentinels:

```fai
let mouse = rl.getMousePosition ()
let moved = rl.isMouseButtonPressed MouseButton.Left
let keyOpt = rl.getKeyPressed ()   // Option Key.Key (None when no key queued)
let charOpt = rl.getCharPressed () // Option Char
let gestures = rl.getGestureDetected () // Option Gesture.Flags
```

Wrap world-space rendering with `beginMode2D` / `endMode2D`:

```fai
let camera = {
  offset = { x = 480.0, y = 270.0 },
  target = { x = playerX, y = playerY },
  rotation = 0.0,
  zoom = 1.0
}
let _ = rl.beginMode2D camera
let _ = rl.drawRectangle 0 0 100 100 Color.maroon
rl.endMode2D ()
```

---

## 6. Images, textures & resource ownership

Because Fai has no finalizers and cannot express linear/move semantics across FFI, `raylib-fai` follows explicit ownership rules:

- **Image & Wave operations return new copies**: `imageCrop`, `imageResize`, `imageDrawCircle`, `imageKernelConvolution3x3`, `waveCrop`, `waveFormat`, etc. run on a copy in the C shim so the input record stays valid. **Unload both** when finished:

```fai
let paper = rl.genImageColor 160 120 Color.blue
let marked = rl.imageDrawCircle paper 80 60 36 Color.red
let texture = rl.loadTextureFromImage marked
let _ = rl.unloadImage paper
let _ = rl.unloadImage marked
// ... render using `texture` ...
rl.unloadTexture texture
```

- **Texture updates from CPU images**: use `rl.updateTextureFromImage texture image` or `rl.updateTextureRecFromImage texture rec image` (both return `Bool`, returning `false` without mutating if sizes/formats do not match).
- **Special ownership cases**:
  - `genTextureMipmaps texture`: mutates the GPU texture in place and returns the updated `Texture` record; unload once.
  - `getGlyphInfo font ch`: returns a `GlyphInfo` whose `image.data` belongs to `font`; unload `font`, **never** the glyph's `image`.
  - `loadImageAnim file`: returns `{ image, frames }`; `image.data` holds all animation frames, while copying/editing that image keeps only the first frame.
- **Validity checks**: `Image.isValid`, `Texture.isValid`, `RenderTexture.isValid`, `Font.isValid`, `Shader.isValid`, `Wave.isValid`, `Sound.isValid`, `Music.isValid`, `AudioStream.isValid` (and corresponding `*.invalid` zeroed records).

---

## 7. Audio

Initialize the audio device once, check `isAudioDeviceReady ()`, and unload audio resources before closing the device:

```fai
let _ = rl.initAudioDevice ()
let ready = rl.isAudioDeviceReady ()
let sound = if ready then rl.loadSound "examples/resources/beep.wav" else Sound.invalid
// ... inside your loop: if ready && rl.isKeyPressed Key.Space then rl.playSound sound else () ...
let _ = if ready then rl.unloadSound sound else ()
rl.closeAudioDevice ()
```

For streaming music (`loadMusicStream`), call `rl.updateMusicStream music` once per frame while playing.

---

## 8. Shaders

Load both vertex+fragment shaders (`loadShader` / `loadShaderFromMemory`) or fragment-only shaders using raylib's default vertex shader (`loadFragmentShader` / `loadFragmentShaderFromMemory`), then set uniforms with the typed setters (`setShaderValueFloat`, `setShaderValueInt`, `setShaderValueVec2`, `setShaderValueVec3`, `setShaderValueVec4`, `setShaderValueMatrix`, `setShaderValueTexture`):

```fai
let shader = rl.loadFragmentShaderFromMemory fragmentSource
let loc = rl.getShaderLocation shader "u_color"
let _ = rl.setShaderValueVec4 shader loc 0.85 0.25 0.35 1.0
let _ = rl.beginShaderMode shader
let _ = rl.drawRectangle 24 366 220 80 Color.white
let _ = rl.endShaderMode ()
rl.unloadShader shader
```

---

## 9. Pure color math

`Color` is opaque (`0xRRGGBBAA`) with raylib's color helpers implemented directly in pure Fai (no `Graphics` effect needed) in `src/Color.fai`:

```fai
let c = Color.make 255 128 0 255
let faded = Color.fade c 0.5
let tinted = Color.tint (Color.fromHsv 200.0 0.8 0.9) Color.raywhite
let mid = Color.lerp Color.black Color.white 0.5
let packed = Color.rgba mid
```

See [examples/Gallery.fai](../examples/Gallery.fai) for a complete runnable showcase of shapes, UTF-8 text, images/textures, input/point buffers, 2D cameras/shaders, and audio.
