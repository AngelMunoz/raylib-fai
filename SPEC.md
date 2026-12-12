# raylib-fai: implementation specification

This is the handoff for building the rest of the binding. It records what exists
and was verified, the constraints that fix the design, the rules to follow, the
scope in priority order, and the work split into tasks.

It was written against `fai 0.1.0` and raylib 6.2 on Windows on ARM, on
2026-12-11. Facts marked **verified** were observed on that machine. Anything
else is marked **documented** (stated by the compiler or raylib, not exercised
here), **unverified**, or **decision** (a design choice this project makes).

## 1. What this project is

A Fai package that exposes raylib 6.2 as a capability. A program never calls
raylib directly: it receives a `Raylib.Graphics` instance through its runtime,
and every use shows up as the `Graphics` effect in the program's signatures.
Between Fai and raylib sits one C shim, because Fai's FFI speaks a marshalled,
scalar-only C ABI and raylib speaks `float`, structs by value and C strings.

The repository is the package: Fai sources, the shim source, the tooling that
fetches the prebuilt raylib and builds the shim, examples, tests and this
document. The compiler is not ours to change; nothing here needs a change to it.

## 2. Current state

### 2.1 Built and verified

| Piece | State |
|---|---|
| `fai.toml` | library `raylib-fai` 0.1.0, `fai-version = "^0.1.0"`, `test-dir`, one executable `hello-world`, native requirements for `windows/aarch64` |
| `shim/raylib_fai_shim.c` | 14 exports: window (4), drawing and timing (5), keyboard (2), shapes (2), text (1) |
| `src/Raylib.fai` | the `Graphics` interface (14 methods) and the instance `native` |
| `src/Color.fai` | opaque `Color`, `make`, `rgba`, four named colors, two contracts |
| `examples/HelloWorld.fai` | opens a window, draws 120 frames, closes |
| `tests/ColorSpec.fai` | three named cases |
| `tools/` | `fetch-raylib.ps1`, `build-shim.ps1`, `build-exe.ps1`, `vsenv.ps1` |

Verified with the installed `fai 0.1.0` on the reference machine:

- `fai check`, `fai fmt` and `fai test` are clean; five tests pass.
- `fai run -C . --no-daemon` (JIT) loads the shim DLL, opens the window, draws
  120 frames and exits 0 in about 2.7 s.
- `tools\build-exe.ps1` (AOT) links the shim's import library. The executable,
  placed beside the DLL, draws the same frames and exits 0 in about 3.5 s.
- raylib reports the GLFW backend and OpenGL 4.6 core through Mesa on D3D12 on
  the Adreno GPU, so native ARM64 processes get hardware GL on that device.

### 2.2 Not built

Every other raylib function, every other target, and the generator.

## 3. Environment

**Reference machine (verified):** Windows 11 on ARM64 (Qualcomm Snapdragon,
Adreno GPU), `fai 0.1.0` for `aarch64-pc-windows-msvc` (its `build-info` reports
the target), Visual Studio 2026 Community with MSVC toolsets 14.52 and 14.53.

| Need | For |
|---|---|
| `fai` 0.1.x on `PATH` | everything |
| Visual Studio or Build Tools with the C++ toolchain for the machine's architecture | building the shim; `fai build`, which drives `link.exe` |
| Internet access, once | downloading the raylib archive (2.4 MB for Windows ARM64) |
| `git` | only when the package is consumed as a Git dependency |

Not needed: CMake, a raylib source checkout, a C package manager, or any scripting
runtime other than PowerShell (which every `tools\*.ps1` uses, including the
wrapper generator).

All tooling is PowerShell, written and verified with PowerShell 7 on Windows.
It uses only built-in cmdlets, so no module has to be installed.

On this machine `cl.exe` for ARM64 is installed but not on `PATH`:
`tools\vsenv.ps1` runs commands inside the Visual Studio environment
(`vcvarsamd64_arm64.bat` for `aarch64-pc-windows-msvc`, `vcvars64.bat` for
`x86_64-pc-windows-msvc`). Only toolsets from 14.52 on have the ARM64 compiler
and libraries.

## 4. Constraints that fix the design

### 4.1 Fai's FFI

Sources in the compiler repository: `crates/fai-types/src/query.rs`
(the marshallable check), `crates/fai-codegen/src/emit.rs`
(`marshalled_foreign`), `docs/CLI.md`, `llms.txt`.

1. A user `foreign` is module-private and its signature must name a capability
   in its effect row (`FAI5002`); it is reached only through an interface instance.
2. Arguments and results must be `Int`, `Float`, `Bool`, `String` or `Unit`;
   anything else is `FAI5003`. No pointers, buffers, structs, fixed-width
   integers, `float`, or function pointers cross the boundary.
3. The native ABI is:

   | Fai | C |
   |---|---|
   | `Int`, `Bool` | `int64_t` |
   | `Float` | `double` |
   | `String` argument | two arguments: `const char *ptr, int64_t len`, borrowed for the call |
   | `String` result | `const char *` returned, with a trailing `int64_t *out_len` parameter |
   | `Unit` | no argument / `void` |

4. A `String` argument is not NUL-terminated and may contain NULs; a slice view
   points into the middle of a buffer. A `String` result is copied before the
   arguments are released, so it may borrow an argument's buffer.
5. `example` and `forall` cannot call a capability (`FAI6004`).

### 4.2 Fai packages and native dependencies

Source: `docs/PACKAGES.md`.

1. A package is a Git repository plus an optional subdirectory, released with
   path-scoped tags (`v1.2.3` for a root package).
2. `[native]` and `[platform.native]` list `library-dirs`, `libraries`,
   `objects` and `frameworks`. Relative paths resolve against the owning
   package and the requirements propagate to every consumer. AOT links them;
   JIT loads the shared libraries.
3. There is no native source-build or binary-download subsystem: a package
   cannot build or download native code, and Fai never invokes a C compiler.
4. `fai build` on Windows drives `link.exe`, found through the developer
   environment's `VCToolsInstallDir`, then `PATH`, or through `FAI_LINKER`
   (**documented**; only the developer-environment route was exercised).
5. Fai executables link the static C runtime (**verified**: the linker names
   `libucrt.lib` as the provider of the CRT symbols).

### 4.3 raylib 6.2

1. 567 exported functions, 35 struct types and 6 callback types (Appendix A).
2. Official packages exist per target. `raylib-6.2_winarm64_msvc16.zip` holds
   `include/raylib.h`, `raymath.h`, `rlgl.h`, a static `raylib.lib`, and
   `raylib.dll` with `raylibdll.lib`. **The static library is built against the
   dynamic C runtime** (verified: its objects import the UCRT).
3. The default desktop build uses GLFW and loads OpenGL at run time; there is no
   `opengl32` import (verified with `dumpbin`).
4. `src/raylib.h` at tag `6.2` is the contract: the `RLAPI` declarations, the
   struct layouts and the enumeration values. Read it; do not work from memory.

## 5. Architecture

```
Fai program -- r.raylib.drawText ... --> Graphics instance (src/Raylib.fai)
                                             |  private `foreign` declarations
                                             v
                        raylib_fai_shim.dll  (shim/raylib_fai_shim.c, raylib linked in)
                                             |  plain C calls
                                             v
                                          raylib 6.2
```

One call, `r.raylib.drawText "hi" 10 10 20 color`:

1. The instance method unpacks the color with `Color.rgba` and calls the private
   foreign `drawTextRaw`.
2. Fai marshals the arguments: the string becomes a `(ptr, len)` pair, each
   `Int` an `int64_t`.
3. The shim copies the text into a NUL-terminated buffer, converts the color
   and calls `DrawText`.
4. Control returns to Fai, which releases its arguments.

Artifacts per target, under `native/<target>/` (not committed):

| File | Produced by | Used by |
|---|---|---|
| `raylib/include/`, `raylib/lib/` | `fetch-raylib.ps1` | `build-shim.ps1` |
| `raylib_fai_shim.dll` | `build-shim.ps1` | `fai run` loads it; a built executable needs it beside it |
| `raylib_fai_shim.lib` | `build-shim.ps1` | `fai build` links it |
| `raylib_fai_shim.obj`, `.exp` | `build-shim.ps1` | intermediates |

## 6. Native layer: the shim

### 6.1 Naming

- One shim export per raylib function: `fai_rl_` plus the function in snake
  case (`InitWindow` → `fai_rl_init_window`).
- Field getters for a returned struct: `fai_rl_last_<struct>_<field>` (6.4).
- Every export carries `FAI_RL_EXPORT`.

### 6.2 Type mapping

| raylib | Shim | Fai |
|---|---|---|
| `int`, `unsigned int` | `int64_t` | `Int` |
| `bool` | `int64_t`, 0 or 1 | `Bool` |
| `float`, `double` | `double`, narrowed at the call | `Float` |
| `const char *` in | `const char *ptr, int64_t len` | `String` |
| `const char *` out | `const char *` plus `int64_t *out_len` | `String` |
| `Color` | `int64_t`, `0xRRGGBBAA` | opaque `Color.Color` |
| `Vector2` | two `double` | record `Vector2.Vector2` |
| `Rectangle` | four `double` | record `Rectangle.Rectangle` |
| other struct by value | flattened scalars, field order | a record with the same fields |
| struct returned | first scalar returned, rest through getters | a record built from the getters |
| enumeration | `int64_t` | a union with `toInt` |
| pointers, buffers, callbacks, variadic | not mapped | see 6.6 |

Rules:

- The public method keeps raylib's parameter order. A `String` stands where the
  `const char *` was; flattened fields stand where a struct was.
- A narrow return (`bool`, `int`, `unsigned int`) is widened in the shim, never
  by declaring the Fai result `Bool` over a C `bool`: the upper bits of a C
  `_Bool` or `int` return are not defined by the ABI.
- `float` parameters are `double` on the wire and cast at the call.

### 6.3 Strings

raylib takes NUL-terminated strings. Every string parameter is copied with
`fai_rl_text_init` into a NUL-terminated buffer: on the caller's stack for up to
1023 bytes, otherwise on the heap, released by `fai_rl_text_free`. Text with an
embedded NUL is cut at the NUL.

A raylib function that returns a `const char *` it owns (`GetMonitorName`,
`GetGamepadName`, `GetClipboardText`) is wrapped as a `String` result: the shim
computes `strlen` into `out_len`, or returns `("", 0)` for `NULL`. A function
that returns memory the caller must free (`LoadFileText`) copies into the Fai
string and releases the original inside the shim.

### 6.4 Structs

**Decision: plain-data structs become Fai records; nothing is kept in a native
registry.** raylib's `Texture`, `Image`, `Font`, `RenderTexture`, `Shader` and
`GlyphInfo` are values with scalar or pointer fields. The binding represents
each as a record with raylib's fields; a pointer field (`Image.data`,
`Font.recs`, `Font.glyphs`, `Shader.locs`) is an `Int` holding the address.
The shim reassembles the C struct from the fields at each call. Unloading stays
explicit (`unloadTexture`); Fai has no finalizers.

**Struct results.** Fai can return one scalar from a foreign. A shim function
that returns a struct stores it in a static slot for that struct type, returns
the first integer field (or `0`), and one getter per field reads the slot. The
Fai wrapper reads every field immediately, before any other foreign call:

```c
static Vector2 fai_rl_last_Vector2;
FAI_RL_EXPORT int64_t fai_rl_get_monitor_position(int64_t monitor) {
  fai_rl_last_Vector2 = GetMonitorPosition((int)monitor);
  return 0;
}
FAI_RL_EXPORT double fai_rl_last_vector2_x(void) { return (double)fai_rl_last_Vector2.x; }
FAI_RL_EXPORT double fai_rl_last_vector2_y(void) { return (double)fai_rl_last_Vector2.y; }
```

```fai
internal monitorPosition : Int -> Vector2.Vector2
let monitorPosition monitor =
  let _ = getMonitorPositionRaw monitor
  { x = lastVector2XRaw (), y = lastVector2YRaw () }
```

The slot is per struct type, so wrappers must not interleave foreign calls
between the call and its getters. Document this at the slot.

**Out-parameters that return a struct** (`GenTextureMipmaps(Texture2D *)`) use
the same slot: the wrapper passes the record's fields, the shim builds the
struct, calls with its address, stores the result and the wrapper rebuilds the
record from the getters.

### 6.5 Enumerations

**Decision: an enumeration used in a bound signature becomes a Fai union with a
`toInt` function**, named after raylib's type (`KeyboardKey` → module `Key`,
constructors `KeyEscape`, `KeySpace`, ...; `MouseButton`; `GamepadButton`;
`TraceLogLevel` → `LogType`; `BlendMode`; `MouseCursor`; `PixelFormat`;
`TextureFilter`; `TextureWrap`). The shim takes and returns `int64_t`; the Fai
wrapper converts with `toInt` or a `match`. A function returning an enumeration
(`GetKeyPressed`, `GetGamepadButtonPressed`) returns the union built from the
integer, with the unknown value mapped to raylib's `_NONE`/`0` member.

Flag masks (`ConfigFlags`, `Gesture`) are sets of bits and stay `Int`, with named
constants in their module (`Config.resizable`, `Config.fullscreen`), combined
with the bitwise `Int` intrinsics.

### 6.6 Not mapped

| Category | Count in raylib 6.2 | Policy |
|---|---|---|
| Binary buffers: `void *`, `unsigned char *`, pixel data, audio samples, uniform arrays | 115 functions take or return a pointer | **Blocked** by the FFI (no buffer marshalling). Not attempted. |
| Callbacks (6 types, 10 setters) | 10 | Not attempted. None is needed for a game or for raygui. |
| Variadic (`TraceLog`) | 1 | Not bound. `setTraceLogLevel` is bound. |
| C string and memory utilities (`TextCopy`, `TextFormat`, `MemAlloc`, ...) | about 40 | Not bound: Fai's `String`, `Int`, `Float` and `Char` cover them. |
| File utilities (`LoadFileData`, `SaveFileText`, ...) | about 15 | Not bound: Fai's `FileSystem` capability covers them. |

A function that needs a pointer array of fixed small size (`DrawLineStrip`,
`DrawTriangleFan`, `CheckCollisionPointPoly`) can get explicit fixed-size
variants later (`drawLineStrip3` taking three points). Treat that as an
enhancement, not as part of the first pass.

### 6.7 Building and linking

**Decision: the shim is one DLL with raylib linked into it statically, and both
run paths use that DLL.**

- `build-shim.ps1` compiles `shim/raylib_fai_shim.c` with `/MD /O2` and links
  `/DLL` against `raylib.lib`, `user32`, `gdi32`, `winmm`, `shell32` and the
  CRT import libraries, producing the DLL and its import library.
- `fai.toml` declares `libraries = ["raylib_fai_shim"]` and a `library-dirs`
  entry per target. `fai run` loads the DLL from there; `fai build` links the
  import library. The DLL's own dependencies (the system DLLs plus the Visual
  C++ runtime DLLs) resolve through the normal loader search.
- A built executable needs `raylib_fai_shim.dll` beside it, so `build-exe.ps1`
  writes executables into `native/<target>/`.

Why not the static library: linking `raylib.lib` straight into a `fai build`
executable fails with 31 unresolved `__imp_*` symbols (**verified**). Fai links
the static CRT and raylib's objects import the dynamic one. Adding `ucrt.lib`
would mix two C runtimes in one process; the DLL keeps raylib's CRT inside the
DLL. A single-file executable would need raylib rebuilt with `/MT` (**unverified**;
see task T8).

`fai build` needs `link.exe` on `PATH` or `VCToolsInstallDir` set (**verified**:
outside the developer environment it fails with `FAI0003: program not found`).
Always build through `tools\build-exe.ps1`.

### 6.8 Pitfalls already hit

- **A struct returned by value that points into itself.** The first string
  helper returned a struct holding `char stack[1024]` and `char *text` pointing
  into it. The copy's pointer dangled and the cleanup called `free` on a stack
  address. Windows aborts such a process with `0xC0000409` and prints nothing;
  the Application event log (events 1000 and 1001, bucket `BEX64`) names the
  faulting module. That is why `fai_rl_text_init` takes an output pointer.
- **The JIT worker hides crashes.** When the worker dies, `fai run` exits 1 with
  no diagnostic. To debug, build the AOT executable and run it directly: its
  exit code is real.
- **Console output is slow per line.** With two `writeLine` calls per frame, the
  example took 11.7 s instead of 3.5 s for 120 frames, about 35 ms per line
  (measured in the AOT run with redirected output; cause not investigated). Do
  not write to the console per frame, and do not trace through it.

## 7. Fai layer

### 7.1 Module layout

Now: `Color.fai` and `Raylib.fai` (interface, foreigns and instance together).

Target, as the API grows:

| Module | Holds |
|---|---|
| `Color`, `Vector2`, `Rectangle`, `Camera2d`, `Texture`, `Image`, `Font`, `RenderTexture` | the types, as records or opaque types, with their helper functions and contracts |
| `Key`, `MouseButton`, `GamepadButton`, `LogType`, `BlendMode`, `MouseCursor`, `Config`, ... | enumeration unions with `toInt`, and flag constants |
| `Window`, `Drawing`, `Input`, `Shapes`, `Text`, `Textures` | per area: private `foreign` declarations and `internal` functions over Fai types |
| `Raylib` | the public `Graphics` interface and the public instance `native`, composed from the `internal` functions |

Sibling modules of one package see each other without imports, and `internal`
functions are visible across the package but not to consumers. The `foreign`
declarations stay private to the file that uses them.

### 7.2 Naming

| raylib | Shim | Fai foreign (private) | Fai method (public) |
|---|---|---|---|
| `InitWindow` | `fai_rl_init_window` | `initWindowRaw` | `initWindow` |
| `SetTargetFPS` | `fai_rl_set_target_fps` | `setTargetFpsRaw` | `setTargetFps` |
| `KEY_ESCAPE` (`KeyboardKey`) | `256` | — | `Key.escape : Key.Key` |
| `FLAG_WINDOW_RESIZABLE` | `4` | — | `Config.resizable : Int` |
| `LOG_WARNING` | `4` | — | `LogType.warning` |
| `RAYWHITE` | `0xF5F5F5FF` | — | `Color.raywhite` |
| `Texture2D` | `struct Texture` | — | `Texture.Texture` |

Acronyms are lower-cased (`setTargetFps`, `getFps`, `drawTextCodepoints`).
Interface members are listed alphabetically, as the standard library does.

### 7.3 Types

- `Color` is opaque over the packed integer, with `make` and `rgba` public.
- **Pure color math is implemented in Fai, not bound.** `Fade`, `ColorToInt`,
  `ColorNormalize`, `ColorFromHSV`, `ColorToHSV`, `ColorTint`, `ColorBrightness`,
  `ColorContrast`, `ColorAlpha`, `ColorAlphaBlend` and `ColorLerp` do not touch
  the GPU; port their formulas from raylib's `src/rtextures.c`, where all of
  them live, and cover each with an `example`. Compute in `Float`; a last-digit difference
  from raylib's `float` arithmetic is acceptable and documented.
- `Vector2`, `Rectangle` and `Camera2D` are transparent record aliases:
  `{ x : Float, y : Float }`, `{ x : Float, y : Float, width : Float, height : Float }`,
  `{ offset : Vector2, target : Vector2, rotation : Float, zoom : Float }`.
- Resource types are records with raylib's fields (6.4), named as raylib names
  the underlying struct: `Texture` (not `Texture2D`), `RenderTexture`, `Image`,
  `Font`. Each gets an `isValid` function mirroring raylib's `IsTextureValid`.

### 7.4 The capability interface

One interface, `Graphics`, holds every bound function as a method, each with the
effect `{ Graphics }`. It is a capability because its methods carry effects, so
it cannot be used in contracts and a test uses a pure stand-in instead.

**The interface must not share a name with its module.** In another file the
bare name `Raylib` is the module, so an interface called `Raylib` would be
shadowed and an effect row `{ Raylib }` would silently drop it (verified:
`FAI5001` with a reduced effect row). The interface is `Graphics`; users write
`Raylib.Graphics` in signatures and `r.raylib.drawText` at call sites.

**Splitting the interface** (audio, 3D) is an open question (section 12).

### 7.5 Runtime integration and threading

A program builds its runtime record in the entry file:

```fai
public type AppRuntime = { console : Console, raylib : Raylib.Graphics }
let runtime = { console = stdConsole, raylib = Raylib.native }
public main : AppRuntime -> Unit / { Console, Raylib.Graphics }
```

All raylib calls must come from the thread that called `initWindow`. Fai runs
`main` on the process main thread unless the program needs the scheduler, which
it does once it uses `Concurrency` or `Net`. **A raylib program must not use
`Concurrency` or `Net`**, or its `main` task may move between worker threads.
This is a documented limit of the binding, not enforced by the compiler.

### 7.6 Fai idioms you will need

Each of these cost a debugging round; all are verified.

- **Interface and module need different names** (7.4).
- **Functions that call the capability need a signature.** Method dispatch is
  type-directed; with an unannotated parameter the fields are inferred as a plain
  record and the call fails with `FAI3001`. Write
  `go : AppRuntime -> Int -> Unit / { Raylib.Graphics }`.
- **No constructor pattern in a parameter position.** `let rgba (Color v) = v`
  is rejected when the program runs (`FAI7001`); write `let rgba c = match c with | Color v -> v`.
- **A multi-statement body is a chain of `let _ = …`**, ending in the result
  expression. Bare expressions on consecutive lines do not sequence.
- **A named suite is discovered from `tests/`** by a `tests : Test.Suite Test.Context { }`
  binding. It is skipped, with the compile errors reported, if any code it
  reaches does not lower.
- **Unlabeled `example`s are listed under the nearest preceding declaration's
  name**, so two examples in a row both print as that binding. Cosmetic; ignore.
- Run `fai fmt` after edits; the formatter owns the layout.

## 8. Scope and priorities

### 8.1 Tiers

**P1: the core loop, about 150 functions.** What a 2D game needs.

| Area | Sections in `raylib.h` | Notes |
|---|---|---|
| Window | Window-related | all scalar queries and setters; `setWindowIcon` takes an `Image` |
| Drawing | Drawing-related | `beginDrawing`, `beginMode2D`, scissor, blend, their `end*` |
| Timing | Timing-related | `getFrameTime` returns `Float` |
| Input | Input Handling, Cursor-related | keyboard, mouse, touch, gamepad; enumerations typed |
| Shapes | Basic Shapes Drawing, Basic shapes collision | the pointer-array draws are skipped (6.6) |
| Text | Text drawing, Font loading | default-charset `loadFontEx` (see 8.3) |
| Color | Color/pixel | implemented in Fai (7.3) |
| Textures | Texture loading, configuration, drawing | image, texture, render texture, filters, `exportImage`, `takeScreenshot` |

**P2: the rest of the 2D set.** Monitor information, window icons, the shapes
texture, image generation, manipulation and drawing (the `Image*` functions,
about 65), font information and glyph records, and fixed-size variants for the
pointer-array draws.

**P3: beyond 2D.** The 3D camera and basic 3D drawing, models with scalar
parameters, non-streaming audio, shaders with scalar uniforms.

### 8.2 Excluded by policy

C string, memory and file utilities; variadic logging; the callback setters; VR
stereo; automation-event recording.

### 8.3 Blocked or partly blocked by the FFI

| Need | Blocked functions | Way around |
|---|---|---|
| A byte buffer | `LoadImageFromMemory`, `UpdateTexture`, `GetImageData`-style pixel access, `SetPixelColor`, audio sample updates, uniform arrays | None. Load from files instead. |
| A pointer array | `DrawLineStrip`, `DrawTriangleFan`, `DrawTriangleStrip`, `CheckCollisionPointPoly`, `CheckCollisionLines`, `SetWindowIcons` | Fixed-size variants (P2) |
| Codepoint list | `LoadFontEx`, `DrawTextCodepoints`, `MeasureTextCodepoints`, `GenImageFontAtlas` | `loadFontEx` calls raylib with `NULL, 0` (raylib's default charset); custom codepoints stay unavailable |
| A function pointer | the 10 setters | None needed |

## 9. Generator

**Decision: generate the regular shapes, hand-write the exceptions.** Each
regular function costs one line of C, one `foreign`, one interface member and
one instance member; 150 of them by hand is error-prone and the interface must
stay alphabetized.

`tools/gen-wrappers.ps1` (PowerShell, built-in cmdlets only):

1. Parse every `RLAPI` declaration in `native/<target>/raylib/include/raylib.h`:
  return type, name, parameter list, and the section heading above it.
2. Read `tools/allowlist.txt`: one raylib function per line, `#` comments allowed.
3. For each allowed function, classify it with the table in 6.2 and emit:
   - C into `shim/generated/raylib_fai_shim_gen.c`;
   - a module with private `foreign` declarations and `internal` functions;
   - the interface members and instance members, merged into `Raylib.fai`
     between marker comments.
4. Stop with an error on anything it cannot classify, so a new shape is a
  deliberate decision rather than a wrong wrapper.

`tools/overrides.txt` maps a function to hand-written code when the regular
rule is wrong for it.

Generated files are committed. Regenerate with `tools\gen-wrappers.ps1`, run
`fai fmt`, and review the diff.

Acceptance for the generator: regenerating the 14 existing functions must
reproduce the hand-written shim and Fai code (modulo formatting) before it is
trusted for new functions.

## 10. Verification

Per batch of functions:

1. `fai check -C . --no-daemon` is clean.
2. `fai fmt -C . --no-daemon` changes nothing.
3. `fai test -C . --no-daemon` passes: contracts beside pure helpers, named
   suites for `toInt` tables, color math and record helpers.
4. An example calls every new function at least once, draws a fixed number of
   frames and exits by itself.
5. `fai run -C . --no-daemon` shows the window and exits 0.
6. `tools\build-shim.ps1`, then `tools\build-exe.ps1 -Bin <example>`, then run
   the executable beside the DLL: exit 0.

Example rules: self-terminating (a frame count, or `windowShouldClose`), no
reliance on focus or timing, one summary line on the console at most, no
per-frame console output.

CI can run `check`, `fmt` and `test` only: they need no native artifacts, and
no runner has a display. The run and build steps are manual.

Known limits to respect:

- A supervised run is killed at `FAI_RUN_TIMEOUT_MS`, 300 s by default
  (**documented**; the limit was observed with a 60 s setting). Interactive
  programs are AOT builds.
- A crash in the JIT worker gives no diagnostic (6.8).

## 11. Repository, versioning, distribution

**Decision: its own repository, not a directory of a source-package monorepo.**

It is the only package that carries native artifacts and a native build step;
it tracks raylib's releases; and it is useful beyond one application. A pure
Fai monorepo stays source-only, with CI lanes that never touch a C compiler. An
application monorepo consumes this package as a Git dependency and, during
development, overrides it with a local path:

```toml
[dependencies]
raylib = { git = "<this repository>", version = "^0.1.0" }

[[overrides]]
replace = { git = "<this repository>" }
with = { path = "../raylib-fai" }
```

- Version `0.x` until the P1 surface is stable; a minor per raylib minor it is
  verified against. `RAYLIB_VERSION` is exposed as `Raylib.version : String`.
- Native artifacts are never committed. `fetch-raylib.ps1` pins the version and
  the SHA-256 of each verified archive.
- `fai.toml` gains a `[[platform]]` block per verified target. Windows ARM64 is
  verified; x64 Windows, macOS and Linux are not.
- Before the first release: choose a license for the shim and Fai sources
  (raylib itself is zlib-licensed), add `changelog.md`, and tag `v0.1.0`.

## 12. Work breakdown

Tasks are ordered; each is small enough to verify on its own.

| Id | Task | Done when |
|---|---|---|
| T1 | **Types.** Add `Vector2`, `Rectangle`, `Camera2d` records; `Key`, `MouseButton`, `GamepadButton`, `LogType`, `BlendMode`, `MouseCursor` unions with `toInt`; `Config` flag constants; `Texture`, `Image`, `Font`, `RenderTexture` records with `isValid`. | Each `toInt` table and helper has a named test; values match `raylib.h`; `fai check`, `fai fmt`, `fai test` clean. |
| T2 | **Generator.** `tools/gen-wrappers.ps1`, `tools/allowlist.txt`, `tools/overrides.txt` per section 9. | Regenerating the existing 14 functions reproduces the hand-written code; a second regular function of each shape (string, narrow return, `float`, struct parameter, struct result, enum) is generated and verified through both run paths. |
| T3 | **P1 scope.** Fill the allowlist with the P1 sections; hand-write the exceptions; grow `examples/` to cover them. | Every P1 function is bound; the gallery example calls each one and passes the six steps in section 10; P1 functions blocked or variant are listed in `README.md`. |
| T4 | **Port color math to Fai** per 7.3, and remove any bound copies. | One `example` per function with values taken from raylib. |
| T5 | **P2 scope.** Image functions, monitor and icon calls, fixed-size array variants. | As T3. |
| T6 | **x64 Windows.** `[[platform]]` block for `windows/x86_64`; pin the `win64_msvc16.zip` hash. | The hello example runs through both paths on an x64 Windows machine. |
| T7 | **macOS and Linux.** Shim build with clang; `library-dirs` naming (`libraylib_fai_shim.dylib`/`.so`); platform blocks; pin hashes. | Both paths verified on each system. |
| T8 | **Single-file AOT (optional).** Build raylib from source with `/MT` and link it statically. | One `fai build` executable runs with no DLL beside it. |
| T9 | **raygui.** Evaluate `raygui` (immediate-mode GUI over raylib's shape and text calls) as a second package over this shim. | A decision note with the list of raylib functions raygui needs and which are bound. |
| T10 | **Release hygiene.** License, `changelog.md`, CI for `check`/`fmt`/`test`, tag. | Tag `v0.1.0` installs as a Git dependency in a fresh application package. |

## 13. Open questions and risks

- **Splitting the interface.** Whether a second interface (audio, 3D) can have
  methods whose effect is `Graphics` is unverified. If not, everything stays in
  `Graphics`.
- **Performance.** The per-call cost of the foreign path is not measured beyond
  the example (120 frames in about 2 s at a 60 FPS target). A batch of draw
  calls per frame is the workload to measure first.
- **Thread affinity** is a convention (7.5), not enforced.
- **Unicode text.** `drawText` uses the font's glyphs. Custom codepoints need a
  buffer, so only raylib's default charset is available through `loadFontEx`.
- **Resource lifetime.** With no finalizers, an unloaded texture or font leaks
  until the process ends. Document; consider a scoped helper such as
  `Texture.withTexture`.
- **JIT crash diagnostics** are poor (6.8). Keep the AOT path in the loop.
- **The `FAI_LINKER` escape hatch** for `fai build` without a developer
  environment is documented but unverified.

## Appendix A. raylib 6.2 surface

From `src/raylib.h` at tag `6.2`: 567 `RLAPI` functions.

| Module | Functions | Callable from Fai with no shim |
|---|---|---|
| core (window, drawing, timing, input, files) | 187 | 46 |
| textures and images | 122 | 0 |
| shapes | 75 | 0 |
| models (3D) | 71 | 0 |
| audio | 65 | 3 |
| text and fonts | 37 | 2 |
| gestures, camera | 10 | 1 |

Every function by what its shim must do (a function counts once, under its
hardest requirement):

| Requirement | Count |
|---|---|
| Nothing: `void` result, integer, `bool` or `double` parameters | 52 |
| Widen a `bool` or `int` result | 82 |
| Copy a C string | 8 |
| Convert a `float` | 13 |
| Flatten or reassemble a struct by value | 287 |
| Deal with a pointer or buffer | 115 |
| Take a callback | 10 |

Parameters by occurrence: structs by value 550, `int` 308, `float` 192,
pointers 111, `const char *` 96, `unsigned int` 11, `bool` 3, `double` 1.

## Appendix B. The 2D set by category

272 functions from the sections a 2D program uses, classified as above. This is
the P1 and P2 pool; names are raylib's.

- **42 need no shim**: `CloseWindow`, `SetWindowState`, `ClearWindowState`,
  `ToggleFullscreen`, `ToggleBorderlessWindowed`, `MaximizeWindow`,
  `MinimizeWindow`, `RestoreWindow`, `SetWindowPosition`, `SetWindowMonitor`,
  `SetWindowMinSize`, `SetWindowMaxSize`, `SetWindowSize`, `SetWindowFocused`,
  `EnableEventWaiting`, `DisableEventWaiting`, `ShowCursor`, `HideCursor`,
  `EnableCursor`, `DisableCursor`, `BeginDrawing`, `EndDrawing`, `EndMode2D`,
  `EndMode3D`, `EndTextureMode`, `EndShaderMode`, `BeginBlendMode`,
  `EndBlendMode`, `BeginScissorMode`, `EndScissorMode`, `EndVrStereoMode`,
  `SetTargetFPS`, `GetTime`, `SetRandomSeed`, `SetConfigFlags`,
  `SetTraceLogLevel`, `SetExitKey`, `SetMousePosition`, `SetMouseOffset`,
  `SetMouseCursor`, `DrawFPS`, `SetTextLineSpacing`.
- **58 only widen a result**: the window queries (`WindowShouldClose` through
  `GetMonitorRefreshRate`), the cursor queries, `GetFPS`, `GetRandomValue`, all
  keyboard, mouse, touch and gamepad queries, `GetPixelDataSize`, `MeasureText`,
  and the text utilities, which are excluded by policy.
- **8 take a string**: `InitWindow`, `SetWindowTitle`, `SetClipboardText`,
  `TakeScreenshot`, `OpenURL`, `TraceLog` (excluded), `UnloadFileText`
  (excluded), `UnloadUTF8` (excluded).
- **7 convert a `float`**: `SetWindowOpacity`, `GetFrameTime`,
  `GetGamepadAxisMovement`, `SetGamepadVibration`, `SetMouseScale`,
  `GetMouseWheelMove`, `TextToFloat` (excluded).
- **125 take or return a struct**: window icons and positions, `ClearBackground`,
  the mode begins, every shape and collision function, the color functions
  (ported to Fai instead), the font and text functions, and the texture and
  image loaders and draws.
- **31 take a pointer**: `SetWindowIcons`, `DrawLineStrip`, `DrawTriangleFan`,
  `DrawTriangleStrip`, `CheckCollisionPointPoly`, `CheckCollisionLines`,
  `UpdateTexture`, `UpdateTextureRec`, `GenTextureMipmaps` (struct out-parameter;
  supported through the result slot), `GetPixelColor`, `SetPixelColor`,
  `LoadFontEx`, `LoadFontFromMemory`, `GenImageFontAtlas`, `DrawTextCodepoints`,
  `MeasureTextCodepoints`, the codepoint utilities, the memory and file utilities.
- **1 takes a callback**: `SetTraceLogCallback`.
