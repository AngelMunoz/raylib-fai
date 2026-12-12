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
| `fai.toml` | library `raylib-fai` 0.1.0, `fai-version = "^0.1.0"`, `test-dir`, one executable `hello-world`, native requirements for `windows/aarch64`; the workspace root, with `tools/rltool` as its member |
| `shim/raylib_fai_shim.c` | 14 exports: window (4), drawing and timing (5), keyboard (2), shapes (2), text (1) |
| `src/Raylib.fai` | the `Graphics` interface (14 methods) and the instance `native`; `isKeyPressed` and `setExitKey` take `Key.Key` and `setTraceLogLevel` takes `LogType.LogType`; the generated `version` region |
| `src/Color.fai` | opaque `Color`, `make`, `rgba`, and the 26 named colors of the header in the generated `named colors` region |
| `src/Key.fai` and ten siblings | generated from the header: the enumeration unions `Key`, `MouseButton`, `GamepadButton`, `GamepadAxis`, `LogType`, `BlendMode`, `MouseCursor`, `PixelFormat`, `TextureFilter`, `TextureWrap` and `NPatchLayout`, each with `toInt` and `fromInt` |
| `src/Config.fai` | generated: the `ConfigFlags` set as opaque `Flags` with `none`, one value per flag, `combine`, `all`, `contains` and `toInt` |
| `src/Vector2.fai`, `Rectangle`, `Camera2d`, `Texture`, `Image`, `RenderTexture`, `NPatchInfo`, `Font` | hand-written records with the header's fields (7.3); `isValid` states raylib's check and `invalid` is the zeroed record on `Texture`, `Image`, `RenderTexture` and `Font` |
| `tools/rltool` | the generator, in Fai: `Cli`, `Host`, `Commands` and `FakeHost` around the pure core (`Header` over `Model`, `Text` and `Naming`; `Tables`, `Emit`, `Files`, `Gen`). Commands: `help`, `version`, `header`, `gen`, `gen --check` |
| `third-party/raylib/raylib.h` | the vendored 6.2 header the generator reads, with its zlib license |
| `examples/HelloWorld.fai` | opens a window, draws 120 frames, closes; sets `LogType.Warning` and `Key.Escape` |
| `tests/ColorSpec.fai` | three named cases |
| `tests/GeneratedSpec.fai` | fourteen named cases, one per generated module and region |
| `tests/RecordSpec.fai` | nine named cases: construction, nesting, and each validity condition |
| `tools/` | `fetch-raylib.ps1`, `build-shim.ps1`, `build-exe.ps1`, `vsenv.ps1`, until P7 |

Verified with the installed `fai 0.1.0` on the reference machine:

- `fai check`, `fai fmt --check` and `fai test` are clean for the binding and
  for the tool: the seven named suites pass, and so does every `example` and
  `forall` of the generated and the record modules.
- `rltool gen --check` ends with `ok` after a regeneration and `fai fmt`, and
  reports a hand-made change as `error: drift: <path>`.
- `fai run -C . --no-daemon --bin hello-world` draws the same 120 frames and
  exits 0 with the typed `Key` and `LogType` methods.
- `fai run -C . --no-daemon` (JIT) loads the shim DLL, opens the window, draws
  120 frames and exits 0 in about 2.7 s.
- `tools\build-exe.ps1` (AOT) links the shim's import library. The executable,
  placed beside the DLL, draws the same frames and exits 0 in about 3.5 s.
- raylib reports the GLFW backend and OpenGL 4.6 core through Mesa on D3D12 on
  the Adreno GPU, so native ARM64 processes get hardware GL on that device.

### 2.2 Not built

Every other raylib function, every other target, and the function side of the
generator: the records, the allowlist and overrides, the generated C shim and
the area modules. Section 12 is the plan: each phase lists what it delivers and
how it is verified.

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
runtime. No Python.

**Decision: tooling is Fai, so it runs wherever `fai` does.** `tools/rltool`
(section 9) is a Fai package. It generates the binding and is taking over the
native build steps (`fetch`, `build`, `exe`) from the PowerShell scripts. A
PowerShell script stays only until its Fai replacement is verified on Windows,
and uses built-in cmdlets only, under PowerShell 7.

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

1. 619 exported functions, 35 struct types, 21 enumerations and 6 callback types
   (Appendix A; counted from the header on 2026-12-11).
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
explicit (`unloadTexture`); Fai has no finalizers. Verified on 2026-12-11 on
both run paths with a scratch shim against `raylib.lib`: an `Image` returned by
`GenImageColor` crossed as a record whose `data` held the heap address, that
record went back into `IsImageValid`, `ExportImage` and `UnloadImage`, and
`LoadImage` on the exported file did the same. A 63-bit `Int`, a `String` result
and a `Float` result arrived intact.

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

**Decision: an enumeration used in a bound signature becomes a Fai union**,
generated from the header (section 9) in a module named for raylib's type:
`KeyboardKey` → `Key`, `TraceLogLevel` → `LogType`, `MouseButton` as itself.
The constructors are the member names without the enumeration's prefix, so a
program writes `Key.Escape`, `MouseButton.Left` and `BlendMode.Alpha`. A
constructor that would collide with a prelude name or with its own module keeps
the full member name (`LOG_NONE` → `LogType.LogNone`).

Every union has `toInt : Key -> Int`, which is total, and
`fromInt : Int -> Option Key`, which is `None` outside the enumeration. Each
carries an `example` per member and a `forall` round trip, so `fai check` and
`fai test` pin every value without the header.

The shim takes and returns `int64_t`; the Fai wrapper converts with `toInt`. A
function that returns an enumeration with `0` for "none" (`GetKeyPressed`,
`GetGamepadButtonPressed`) returns `Option Key`: `None` for `0`, so no sentinel
reaches a program. `GetCharPressed` likewise returns `Option Char`.

**Decision: a flag mask is an opaque set, not a bare `Int`.** `ConfigFlags` is
`Config.Flags`, opaque over the mask: `Config.windowResizable` is one flag,
`Config.combine` unions two, `Config.all` unions a list, `Config.contains`
tests membership and `Config.toInt` is the mask. `Gesture` follows in P2.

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

The hand-written modules are `Raylib.fai` (the interface and the instance) and
the type modules. Everything else is generated (section 9).

| Module | Holds |
|---|---|
| `Color`, `Vector2`, `Rectangle`, `Camera2d`, `Texture`, `Image`, `Font`, `RenderTexture`, `NPatchInfo` | hand-written: the record types and the resource records, with their helper functions and contracts |
| `Key`, `MouseButton`, `GamepadButton`, `GamepadAxis`, `LogType`, `BlendMode`, `MouseCursor`, `PixelFormat`, `TextureFilter`, `TextureWrap`, `NPatchLayout` | generated enumeration unions with `toInt` and `fromInt` |
| `Config` | the generated `ConfigFlags` set |
| `Window`, `Drawing`, `Timing`, `Input`, `Shapes`, `Textures`, `Text` | generated, one per area: the private `foreign` declarations and the `internal` wrappers over Fai types |
| `Raylib` | the public `Graphics` interface and the public instance `native`, with generated members between marker comments |

A sibling module is reachable by its qualified name (`Color.rgba`) without an
import, and nothing from another module is in scope unqualified: constructors
are module-scoped, so `Key.Escape` and `MouseButton.Left` cannot collide.
`internal` functions are visible across the package but not to consumers. The
`foreign` declarations stay private to the file that uses them.

### 7.2 Naming

| raylib | Shim | Fai foreign (private) | Fai method (public) |
|---|---|---|---|
| `InitWindow` | `fai_rl_init_window` | `initWindowRaw` | `initWindow` |
| `SetTargetFPS` | `fai_rl_set_target_fps` | `setTargetFpsRaw` | `setTargetFps` |
| `GetMonitorPosition` | `fai_rl_get_monitor_position`, `fai_rl_last_vector2_x`, ... | `getMonitorPositionRaw`, `lastVector2XRaw`, ... | `getMonitorPosition` |
| `KEY_ESCAPE` (`KeyboardKey`) | `256` | — | `Key.Escape : Key.Key` |
| `FLAG_WINDOW_RESIZABLE` | `4` | — | `Config.windowResizable : Config.Flags` |
| `LOG_WARNING` | `4` | — | `LogType.Warning` |
| `RAYWHITE` | `0xF5F5F5FF` | — | `Color.raywhite` |
| `Texture2D` | `struct Texture` | — | `Texture.Texture` |

The name rules are in 9.3. In short: the shim name is the function in snake
case with every acronym spelled out (`fai_rl_get_fps`), the Fai name lower-cases
an acronym instead (`getFps`, `getTouchPointId`, `drawTextCodepoints`), and
interface members are listed in the order of `compare` on the method name.

### 7.3 Types

- `Color` is opaque over the packed integer, with `make` and `rgba` public.
- **Pure color math is implemented in Fai, not bound.** `Fade`, `ColorToInt`,
  `ColorNormalize`, `ColorFromHSV`, `ColorToHSV`, `ColorTint`, `ColorBrightness`,
  `ColorContrast`, `ColorAlpha`, `ColorAlphaBlend` and `ColorLerp` do not touch
  the GPU; port their formulas from raylib's `src/rtextures.c`, where all of
  them live, and cover each with an `example`. Compute in `Float`; a last-digit difference
  from raylib's `float` arithmetic is acceptable and documented.
- `Vector2`, `Rectangle` and `Camera2d` (raylib's `Camera2D`) are transparent
  record aliases:
  `{ x : Float, y : Float }`, `{ x : Float, y : Float, width : Float, height : Float }`,
  `{ offset : Vector2, target : Vector2, rotation : Float, zoom : Float }`.
- Resource types are records with raylib's fields (6.4), named as raylib names
  the underlying struct: `Texture` (not `Texture2D`), `RenderTexture`, `Image`,
  `Font`. A record's field order is the header's; `fai fmt` displays it
  alphabetically, and the generator accesses fields by name, never by position.
- Each resource type has a pure `isValid` that states the conditions of
  raylib's check, read from the raylib source:
  - `Texture.isValid`: `id > 0 && width > 0 && height > 0 && format > 0 && mipmaps > 0`
  - `Image.isValid`: the same with `data` in place of `id`
  - `RenderTexture.isValid`: `id > 0 && isValid texture && isValid depth`
  - `Font.isValid`: `baseSize > 0 && glyphCount > 0 && recs <> 0 && glyphs <> 0`
    (raylib's check leaves the texture out)

  The zeroed record of each resource type is its `invalid` value, what raylib
  returns when a load fails; a wrapper never has to invent one.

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
- **A type annotation goes on its own line above the binding.** `let p : T = …`
  inside a body is not a pattern (`FAI1020`); write `name : T` above `let name`.
- **A named suite's effect row lists what its tests use.** A test that reads a
  file makes the suite `Test.Suite Test.Context { FileSystem }`, and a test
  worker's working directory is the directory given to `fai test`, so a test
  that reads a repository file runs from the repository root.
- **When `fai test` panics with `Fixpoint iteration doesn't support
  accumulated values`, a test module does not compile.** `fai check` reports a
  test module's parse errors but does not type-check it. Two causes are known:
  a `Host`-typed binding defined in a test file and used by more than one test
  (or twice in one), and a parse error in a test body. A fake `Host` therefore
  lives in `src` (rltool's `FakeHost`), where tests use it freely.
- **The formatter wraps two things and nothing else.** It sorts record fields
  and puts one constructor, match arm or list element per line when the line
  would pass 100 columns. Beyond that: a `let` line over 100 columns puts its
  right-hand side on the next line, two more spaces in; a record literal over
  100 columns puts one field per line; a signature, a `foreign`, an instance
  member or an `example` is never wrapped. Contracts sit directly under their
  binding with no blank line, and a `//` block directly above a `///` doc
  comment stays glued to it. The generator writes that shape (9.3), so
  `fai fmt --check` holds after a regeneration.
- **A region needs code after it, and its body ends with one empty line.**
  `fai fmt` glues a closing marker onto the declaration above it when only
  comments or the end of the file follow (at the end of a file it becomes a
  trailing comment on the last line), so `src/Color.fai` keeps `rgba` below its
  region. It removes the empty line between a region's header comment and the
  first `///` doc, and the one between a closing marker and the `///` doc that
  follows; it keeps one empty line before the closing marker. So a generated
  body starts with its comment glued to the first doc and ends with one empty
  line. It also merges comment blocks a blank line apart, so a hand-written
  comment above an opening marker joins the module comment above it.
- **A sibling module's type keeps its module name in a type position.** A
  record field is declared `texture : Texture.Texture`; the bare `Texture` is
  `FAI3008: unknown type` there, while a value is read as `Texture.invalid`.
- Run `fai fmt` after edits; the formatter owns the layout.
- **Verify with the compiler, not by reading.** `fai query api <Module>` lists a
  project or dependency module with signatures and contracts;
  `fai query type <Module.function>` gives one signature, for the standard
  library too; `query refs` and `query callers` find the uses of a symbol;
  `fai check --message-format=json` reports with codes and spans. The `E:\fai`
  checkout can be newer than the installed `fai 0.1.0`: trust the query.

## 8. Scope and priorities

### 8.1 Tiers

**P1: the core loop, about 185 functions.** What a 2D game needs. The sections
below hold 220 functions; 17 of them belong with P2 or P3 (monitor information,
the shapes texture, the 3D and shader modes, the cubemap loader) and 18 more
are blocked by the FFI (8.3).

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

**Decision: the generator is a Fai program, and it generates the enumerations
as well as the regular functions.** Each regular function costs one C export,
one `foreign`, one `internal` wrapper, one interface member and one instance
member, and the interface must stay ordered. Generated enumerations take their
values from `raylib.h` itself, so no table is copied by hand. What the header
cannot express is declared by hand in `tools/overrides.txt`.

`tools/rltool` is a Fai package and a workspace member; from the repository
root, `fai run -p rltool -- <command>` runs it. It depends on `errorhandling`
only, and the binding package stays dependency-free.

Its core is pure. Parsing, planning and emitting are functions from text to
`Result` and `Validation`, covered by contracts and named suites. Fallible steps
compose with the `errorhandling` combinators (`Results.bind`, `Traverse`,
`Validation`), never as nested `match` expressions. Only the commands touch the
host, through a `Host 'e` capability record that tests back with a fake.

Fai programs cannot set an exit code, so every command ends its output with one
line, `ok` or `failed`, and reports problems as `error: …` lines on stderr. A
script gates on that last line.

| Command | Does |
|---|---|
| `help`, `version` | usage; the tool's version |
| `header` | what the parser found: counts, and the bound enumerations and structs |
| `gen` | rewrites every generated file and region |
| `gen --check` | writes nothing; fails if any generated file or region differs |
| `fetch`, `build`, `exe` | the native build steps (phase P7). `fetch` downloads with `curl` through the process capability, because the HTTPS client of `fai 0.1.0` fails to connect on Windows |

### 9.1 Inputs

| File | Content |
|---|---|
| `third-party/raylib/raylib.h` | the vendored header, zlib-licensed and committed. It is the contract the generator reads, so generation needs no native artifact and runs in CI. `rltool fetch` checks that a downloaded package carries the same header. |
| `tools/allowlist.txt` | the raylib functions bound through the shim, one per line, grouped by area |
| `tools/overrides.txt` | the declarations the header cannot express |

**Allowlist.** Blank lines and `#` comments are ignored. A line `[area]` opens a
section, and the functions under it become that area's module:

| Area | Module | Holds |
|---|---|---|
| `window` | `Window` | window-related functions |
| `drawing` | `Drawing` | drawing-related functions |
| `timing` | `Timing` | timing and random values |
| `input` | `Input` | keyboard, gamepad, mouse, touch and cursor |
| `shapes` | `Shapes` | shape drawing and collision |
| `textures` | `Textures` | image, texture and render-texture loading, configuration and drawing |
| `text` | `Text` | font loading and text drawing |

The area list is fixed in the tool; `models`, `shaders` and `audio` join with
P3. A name must be an `RLAPI` function in the header and may occur once.

**Overrides.** One directive per line:

| Directive | Meaning |
|---|---|
| `param <function> <parameter> <enum>` | the `int` parameter is that enumeration, or that flag set, in Fai |
| `result <function> Option <enum>` | the `int` result is that enumeration, `0` meaning none |
| `result <function> Option Char` | the `int` result is a codepoint, `0` meaning none |
| `drop <function> <pointer> <count>` | the pointer parameter is always passed `NULL` and the `int` right after it `0`; neither is in the C or the Fai signature |

The header erases enumerations to `int`, which is why their types live here.
Every directive is checked against the header and the allowlist: a stale or
misspelled one is an error, reported as `overrides line <n>: <problem>`
together with every other problem of the run.

**There is no `field` directive.** A record field that raylib types as an
enumeration (`Texture.format`, `NPatchInfo.layout`) stays an `Int`: `fromInt`
is partial, so a value outside the union could not be read back into the
record.

### 9.2 Outputs

| File | Content |
|---|---|
| `src/<Enum>.fai` | one module per bound enumeration (9.3): the union, `toInt`, `fromInt`, an `example` per member and a `forall` round trip |
| `src/Config.fai` | the `ConfigFlags` set: opaque `Flags`, one value per flag, `none`, `combine`, `all`, `contains`, `toInt` |
| `src/<Area>.fai` | per area with functions: the private `foreign` declarations and the `internal` wrappers |
| `src/Slots.fai` | per mapped struct that some function returns or rewrites: the private `foreign` getters, and one `internal` function that reads every field at once |
| `shim/raylib_fai_shim_gen.c` | result slots and getters, struct builders, one export per function |
| `src/Raylib.fai` | interface and instance members, and `version`, between `// <generated: …>` marker comments |
| `src/Color.fai` | the named colors between marker comments |

A generated file is rewritten whole and starts with a "do not edit" line. A
region is the text between its two marker lines, which stay. Its body is its
lines each with their line end, so a body ending in `\n` adds no empty line of
its own; the emitters end a body with one empty line because that is the shape
`fai fmt` keeps (7.6). `fai fmt` is run
after a regeneration; the emitter writes the shape it keeps. The hand-written
`shim/raylib_fai_shim.h` holds the export macro and the text and color helpers.

### 9.3 Rules

**Names.** A C identifier splits into words at these boundaries: a word starts
at the first character, before an upper-case letter that follows a lower-case
letter or a digit, and before an upper-case letter that is followed by a
lower-case one. `DrawTextureNPatch` splits as `Draw`, `Texture`, `N`, `Patch`.

- The shim name is the function's words in lower case joined by `_`, after
  `fai_rl_`: `GetFPS` → `fai_rl_get_fps`, `DrawTextureNPatch` →
  `fai_rl_draw_texture_n_patch`.
- The Fai name lower-cases the first word and capitalizes the rest:
  `GetFPS` → `getFps`, `OpenURL` → `openUrl`, `GetTouchPointId` →
  `getTouchPointId`, `DrawTextureNPatch` → `drawTextureNPatch`.
- A raw foreign is the Fai name with `Raw`. A parameter keeps its raylib name.
- A C parameter is the raylib name in snake case (`posX` → `pos_x`). A `Color`
  parameter is named `rgba`. A string's length parameter is `<name>_len`. A
  leaf field of a struct parameter is `<parameter>_<path>` (`camera_offset_x`).

**Enumerations.** The tool carries this table and generates a module for each
row; an enumeration outside it is reported as unbound.

| raylib type | Module | Kind | Needed from |
|---|---|---|---|
| `KeyboardKey` | `Key` | union | P1 |
| `MouseButton` | `MouseButton` | union | P1 |
| `GamepadButton` | `GamepadButton` | union | P1 |
| `GamepadAxis` | `GamepadAxis` | union | P1 |
| `TraceLogLevel` | `LogType` | union | P1 |
| `BlendMode` | `BlendMode` | union | P1 |
| `MouseCursor` | `MouseCursor` | union | P1 |
| `PixelFormat` | `PixelFormat` | union | P1 |
| `TextureFilter` | `TextureFilter` | union | P1 |
| `TextureWrap` | `TextureWrap` | union | P1 |
| `NPatchLayout` | `NPatchLayout` | union | P1 |
| `ConfigFlags` | `Config` | flags | P1 |
| `Gesture` | `Gesture` | flags | P2 |
| `FontType` | `FontType` | union | P2 |
| `CameraMode`, `CameraProjection`, `CubemapLayout` | same | union | P3 |
| `ShaderLocationIndex`, `ShaderUniformDataType`, `ShaderAttributeDataType` | `ShaderLocation`, `ShaderUniformType`, `ShaderAttributeType` | union | P3 |
| `MaterialMapIndex` | `MaterialMap` | union | P3 |

A constructor is the member name without the enumeration's prefix: the longest
common prefix of the members, cut back to end at `_`. Each `_`-separated part
is capitalized and digits are kept: `KEY_LEFT_SHIFT` → `LeftShift`,
`KEY_KP_0` → `Kp0`, `MOUSE_BUTTON_LEFT` → `Left`. If that would give `Some`,
`None`, `Ok` or `Err`, the module's own name, or a second member's name, the
member keeps its full name instead: `LOG_NONE` → `LogType.LogNone`.

A flag value is the member name without the prefix, in lower camel case:
`FLAG_WINDOW_RESIZABLE` → `windowResizable`, `FLAG_MSAA_4X_HINT` → `msaa4xHint`.

**Generated modules.** A generated file starts with its `module` line, a blank
line, and two comment lines glued to the first doc comment below them:

```fai
module BlendMode

// Generated by rltool from raylib.h 6.2 (BlendMode). Do not edit.
// Regenerate with: fai run -p rltool -- gen
/// raylib's `BlendMode` enumeration.
public type BlendMode =
  | Alpha
```

A union module holds, in this order: the union; `toInt : BlendMode -> Int`
with `example: toInt <Constructor> = <value>` under it for every member; and
`fromInt : Int -> Option BlendMode`, whose match lists each value once (the
first member wins when two share one), followed by `example: fromInt (-1) = None`
and `forall mode: fromInt (toInt mode) = Some mode`. The parameter of both
functions is the module name in lower camel case.

A flags module holds: `public opaque type Flags = | Flags Int`; `none`; one
value per flag in header order, each with a doc comment naming the raylib
member; then, for each flag in the same order, `example: toInt <flag> = <value>`
with the value as eight hexadecimal digits; then `combine`, `all`, `contains`
and `toInt`:

```fai
let combine a b = Flags (Int.or (toInt a) (toInt b))
let all flags = List.foldl combine none flags
let contains flags flag = Int.and (toInt flags) (toInt flag) = toInt flag
```

and under `toInt` the laws `forall a b: toInt (combine a b) = Int.or (toInt a) (toInt b)`
and `forall f: contains (combine f f) f = true`.

**Mapped structs.** The tool carries this table; a signature naming any other
struct is an error.

| C type | Fai type | Fields, in header order |
|---|---|---|
| `Vector2` | `Vector2.Vector2` | x, y |
| `Color` | `Color.Color` | packed into one `int64_t`, `0xRRGGBBAA` |
| `Rectangle` | `Rectangle.Rectangle` | x, y, width, height |
| `Image` | `Image.Image` | data, width, height, mipmaps, format |
| `Texture` (`Texture2D`) | `Texture.Texture` | id, width, height, mipmaps, format |
| `RenderTexture` (`RenderTexture2D`) | `RenderTexture.RenderTexture` | id, texture, depth |
| `NPatchInfo` | `NPatchInfo.NPatchInfo` | source, left, top, right, bottom, layout |
| `Font` | `Font.Font` | baseSize, glyphCount, glyphPadding, texture, recs, glyphs |
| `Camera2D` | `Camera2d.Camera2d` | offset, target, rotation, zoom |

A leaf field is a `float` (crossing as a `Float`), an `int` or `unsigned int`
(as an `Int`) or a pointer (as an `Int` holding the address). A nested struct
is flattened into its leaves, each path joined with `_` (`texture_id`,
`source_width`), and the generator reaches a field by name. A field of any
other type is an error.

**Parameters.**

| C parameter | Fai method | Raw foreign, and C |
|---|---|---|
| `int`, `unsigned int` | `Int` | `Int`, `int64_t` |
| `int` with a `param` directive | the union, or `Config.Flags` | `Int`; C casts to the raylib enumeration type |
| `bool` | `Bool` | `Bool`, `int64_t` |
| `float`, `double` | `Float` | `Float`, `double`, cast to `float` at the call |
| `const char *` | `String` | `String`; a `fai_rl_text` copy, as today |
| `Color` | `Color.Color` | `Int`, unpacked by `Color.rgba` |
| a mapped struct by value | its record | one scalar per leaf field, in header order, named `<parameter>_<path>` and rebuilt by a struct builder |
| a pointer to a mapped struct, when the result is `void` and there is no other pointer | its record; the Fai result is the record as raylib left it | the leaf fields, as above; the shim passes a local's address and stores the result in the slot |
| any other pointer (`const void *`, `unsigned char *`) | `Int`, the address | `Int`, `int64_t`, cast to the pointer type at the call |
| dropped by a `drop` directive | not in the signature | not in the C signature; the call passes `NULL` and `0` |
| anything else | error | |

**Results.**

| C result | Fai method | Shim |
|---|---|---|
| `void` | `Unit` | `void` |
| `void`, with a record written through its pointer parameter | that record | the slot of that struct |
| `int`, `unsigned int` | `Int` | `int64_t` |
| `int` with a `result` directive | `Option Key.Key`, `Option Char` | `int64_t`; the wrapper turns `0` into `None` |
| `bool` | `Bool` | `int64_t`, `0` or `1` |
| `float`, `double` | `Float` | `double` |
| `const char *` | `String` | `const char *` and a trailing `int64_t *out_len`; `("", 0)` for `NULL`. Fai copies at once, so nothing is freed |
| a mapped struct | its record | `void`; the struct goes to its slot and field getters return it |
| `Color`, or anything else | error: color functions are written in Fai (7.3) | |

**Struct results.** One slot per mapped struct, `static Vector2
fai_rl_last_Vector2`, and one getter per leaf field, also through nested
structs: `fai_rl_last_vector2_x`, `fai_rl_last_render_texture_texture_id`. A
getter returns `double` for a `float` and `int64_t` for anything else. The
Fai wrapper calls the function and reads every field before doing anything
else. The slot is per struct type, so two functions that return a `Vector2`
share it; that is safe only because of that rule.

```c
static Vector2 fai_rl_last_Vector2;
FAI_RL_EXPORT void fai_rl_get_monitor_position(int64_t monitor) { fai_rl_last_Vector2 = GetMonitorPosition((int)monitor); }
FAI_RL_EXPORT double fai_rl_last_vector2_x(void) { return (double)fai_rl_last_Vector2.x; }
FAI_RL_EXPORT double fai_rl_last_vector2_y(void) { return (double)fai_rl_last_Vector2.y; }
```

```fai
foreign "fai_rl_get_monitor_position" getMonitorPositionRaw : Int -> Unit / { Graphics }
foreign "fai_rl_last_vector2_x" lastVector2XRaw : Unit -> Float / { Graphics }
foreign "fai_rl_last_vector2_y" lastVector2YRaw : Unit -> Float / { Graphics }

internal getMonitorPosition : Int -> Vector2.Vector2 / { Graphics }
let getMonitorPosition monitor =
  let _ = getMonitorPositionRaw monitor
  { x = lastVector2XRaw (), y = lastVector2YRaw () }
```

**The call.** An `int` is passed as `(int)`, a `float` as `(float)`, a typed
parameter as its raylib enumeration type (`(KeyboardKey)key`,
`(ConfigFlags)flags`), and a string as `t.text ? t.text : ""`.

**Errors.** One run reports every problem it can find: a name missing from the
header, an unknown area, a stale override, a signature that cannot be mapped.
Nothing is written unless the whole plan is clean. The messages are fixed:
`allowlist line <n>: <Function> is not an RLAPI function in raylib.h`,
`<Function> is variadic and cannot be bound`,
`the parameter <Function>.<name> cannot be mapped: <type>`,
`the result of <Function> cannot be mapped: <type>`,
`the field <struct>.<field> cannot be mapped: <type>`, and one message per
directive problem, all prefixed `overrides line <n>: `.

### 9.4 Acceptance

1. With the 14 existing functions in the allowlist, the generated C matches
   the hand-written shim: 11 functions character for character;
   `fai_rl_draw_rectangle` and `fai_rl_draw_text` differ only in the names of
   parameters (`pos_x` for `x`, `pos_y` for `y`, `text_len` for `len`,
   `font_size` for `size`); and `fai_rl_set_trace_log_level` differs only in
   its parameter name (`log_level` for `level`) and in casting to
   `TraceLogLevel` instead of `int`.
2. Every shape is proven by one function through both run paths before it is
   used in bulk: a narrow return (`getFps`), a `float` (`getFrameTime`), a
   string result (`getGamepadName`), a struct parameter (`beginMode2D`), a
   struct result (`getMousePosition`), a struct written through a pointer
   (`genTextureMipmaps`), an enumeration parameter (`isKeyPressed`) and result
   (`getKeyPressed`), and a struct with a pointer field (`loadImage`,
   `isImageValid`, `unloadImage`).
3. `fai fmt --check` and `rltool gen --check` both hold after a regeneration.

## 10. Verification

Per batch of functions, from the repository root:

1. `fai fmt --check -C . --no-daemon` is clean.
2. `fai check -C . --no-daemon` is clean, for the binding and for `tools/rltool`.
3. `fai test -C . --no-daemon` passes: contracts beside pure helpers, named
   suites for the enumeration tables, color math and record helpers, and the
   tool's own suites.
4. `fai run -C . -p rltool --no-daemon -- gen --check` ends with `ok`: the
   generated files match the header, the allowlist and the overrides.
5. An example calls every new function at least once, checks what it can of
   each result, draws a fixed number of frames and exits by itself.
6. `fai run -C . --no-daemon --bin <example>` shows the window and exits 0.
7. `tools\build-shim.ps1`, then `tools\build-exe.ps1 -Bin <example>`, then run
   the executable beside the DLL: exit 0. (P7 replaces both scripts with
   `rltool build` and `rltool exe`.)

Example rules: self-terminating (a frame count, or `windowShouldClose`), no
reliance on focus or timing, one summary line on the console at most, no
per-frame console output. A check that fails is reported in that summary line,
because a Fai program cannot set an exit code.

CI can run steps 1 to 4 only: they need no native artifacts, and no runner has
a display. The run and build steps are manual.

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

- The repository is a Fai workspace whose root is the package, with
  `tools/rltool` as its only member. The binding has no dependencies of its
  own; `errorhandling` belongs to the tool.
- Version `0.x` until the P1 surface is stable; a minor per raylib minor it is
  verified against. `RAYLIB_VERSION` is exposed as `Raylib.version : String`,
  generated.
- Native artifacts are never committed. `fetch-raylib.ps1` pins the version and
  the SHA-256 of each verified archive.
- `fai.toml` gains a `[[platform]]` block per verified target. Windows ARM64 is
  verified; x64 Windows, macOS and Linux are not.
- Before the first release: choose a license for the shim and Fai sources
  (raylib itself is zlib-licensed), add `changelog.md`, and tag `v0.1.0`.

## 12. Work breakdown

The work is a sequence of phases. Each ends with a commit, made only after its
gate has passed, and nothing is pushed. Section 10 is the gate unless a phase
names more. The first plan split the work as T1 to T10; the last column says
which phases took each task.

| Id | Phase | Done when | Covers |
|---|---|---|---|
| P0 | **Repository.** `git init`, `.gitattributes` with LF for every text file, the verified slice as the first commit. | The tree is clean, and `fai fmt --check`, `fai check` and `fai test` pass. | — |
| P1 | **Plan.** This section and the decisions it stands on: Fai tooling (3, 9), enumerations (6.5), names (7.2, 9.3), module layout (7.1). | The spec says what each phase builds. | — |
| P2 | **Tool skeleton.** The workspace root manifest; `tools/rltool` with `Main`, `Cli`, `Host` and `Commands`; `help`, `version`, and a `gen` that says it is not implemented yet. | `fai check` and `fai test` pass for the binding and the tool; `fai run -p rltool -- help` prints the usage and ends with `ok`; `Cli` has named tests. | T2 |
| P3 | **Header parser.** The vendored `raylib.h`; `Model`, `Text`, `Naming` and `Header`: structs with their fields, enumerations with their values, the named colors, the version and every `RLAPI` declaration; the `header` command. | A contract for each shape on a snippet; a named suite on the vendored header finds 619 functions, 35 structs, 21 enumerations and 26 colors; the name rules hold for every example in 9.3. | T2 |
| P4 | **Enumerations.** The P1 rows of the enumeration table, `Config`, the named colors and `version`, as generated files and regions; `isKeyPressed`, `setExitKey` and `setTraceLogLevel` take their types. | Every generated module's contracts pass; `gen --check` ends with `ok`; `fai fmt --check` holds; the example runs and exits 0. | T1 |
| P5 | **Records.** `Vector2`, `Rectangle`, `Camera2d`, `Texture`, `Image`, `Font`, `RenderTexture` and `NPatchInfo`, each with its contracts; `isValid` for the four resource records. | A contract for every `isValid` condition and for each record's construction; `fai fmt --check`, `fai check` and `fai test` pass. | T1 |
| P6 | **Function generator**, in four steps: the allowlist and the overrides, with their errors (a); the plan and the C export (b); the Fai modules and the regions of `Raylib.fai` (c); the nine proofs of 9.4 (d). `build-shim.ps1` compiles the generated file. | (a) to (c): the golden tests hold for the 14, `gen --check` ends with `ok`, and the example runs through both paths. (d): each proof function runs through both paths and the example checks its result. | T2 |
| P7 | **Native tooling.** `rltool build` compiles the shim and `rltool exe` builds an executable beside the DLL, replacing `build-shim.ps1`, `build-exe.ps1` and `vsenv.ps1`; `rltool fetch` downloads, verifies and extracts, replacing `fetch-raylib.ps1`. | Each command does on Windows what its script did, verified here, and the scripts are deleted. The macOS and Linux branches are written and left for the owner to verify. | T6, T7 |
| P8 | **P1 scope**, in six batches that each end with a commit: window and timing; drawing; input; shapes; text; textures. The gallery example grows with each. | Every P1 function is bound, or listed in `README.md` as blocked; the gallery example calls each one; section 10 passes for each batch. | T3 |
| P9 | **Color math** in Fai. | A contract per function with a value taken from raylib, and a `forall` wherever there is a law. | T4 |
| P10 | **P2 scope**: image functions, monitor and icon calls, fixed-size array variants. | As P8. | T5 |
| P11 | **Other targets.** A `[[platform]]` block, a pinned archive hash and a clang build for x64 Windows, macOS and Linux. | Written and reviewed. Each is verified by the owner on that system, because none can run here. | T6, T7 |
| P12 | **Release hygiene.** License, `changelog.md`, CI for steps 1 to 4 of section 10, `README.md`. | CI is green on a fresh checkout. The tag `v0.1.0` is left to the owner. | T10 |
| P13 | **Optional.** The single-file executable, and the raygui decision note. | A decision note for each. | T8, T9 |

A phase is implemented by one subagent from a brief that names its files, its
design and its gate. The brief has no open questions: what it does not settle
is settled here. The gate reviews the diff and runs section 10 before the
commit.

## 13. Open questions and risks

- **Splitting the interface.** Whether a second interface (audio, 3D) can have
  methods whose effect is `Graphics` is unverified. If not, everything stays in
  `Graphics`.
- **Pointer fields as `Int`** are verified on both run paths (6.4). The
  generator's own output repeats the proof in phase P6(d).
- **HTTPS in Fai 0.1.0 does not connect on Windows.** `fai-runtime`'s
  `finish_connect` takes a finished `peer_addr` for a finished handshake, and
  the call fails with socket error 10057; the `fanvm` application works around
  it with `curl`. `fetch` downloads the same way until a compiler release
  fixes it.
- **No exit code.** A Fai program cannot set one, so a tool and an example
  report failure in their last output line and a script checks that line.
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

From `src/raylib.h` at tag `6.2`: 619 `RLAPI` functions.

| Module | Functions | Callable from Fai with no shim |
|---|---|---|
| core (window, drawing, timing, input, files) | 211 | 46 |
| textures and images | 125 | 0 |
| shapes | 75 | 0 |
| models (3D) | 73 | 0 |
| audio | 66 | 3 |
| text and fonts | 59 | 2 |
| gestures, camera | 10 | 1 |

The first version of this table came to 567: it left out 52 functions, among
them the shader management, screen-space and text utility sections. The
"callable" column and the two tables below were taken with that list and are
approximate. `rltool header` prints counts from the header and supersedes them.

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
