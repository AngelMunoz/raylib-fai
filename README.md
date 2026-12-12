# raylib-fai

[raylib](https://github.com/raysan5/raylib) 6.2 for [Fai](https://github.com/Krzysztof-Cieslak/fai):
a `Raylib.Graphics` capability that a Fai program receives through its runtime,
implemented over a small C shim.

**Status: a verified vertical slice.** Fourteen raylib functions (window, drawing,
timing, keyboard, rectangles, text) work through both run paths of `fai 0.1.0` on
Windows on ARM, and the enumerations, the named colors and the version are
generated from `raylib.h`. Everything else is specified, not built. Read
[SPEC.md](SPEC.md) before changing anything; it holds the design, the verified
facts, the scope and the work breakdown.

```fai
// examples/HelloWorld.fai
public main : AppRuntime -> Unit / { Console, Raylib.Graphics }
let main r =
  let _ = r.raylib.initWindow 800 450 "raylib-fai"
  let _ = r.raylib.setTargetFps 60
  go r 0
```

## Try it

You need `fai` 0.1.x on `PATH` and, for the shim and for `fai build`, Visual Studio
with the C++ toolchain for your architecture.

```powershell
tools\fetch-raylib.ps1   # official prebuilt raylib into native/<target>/raylib
tools\build-shim.ps1     # native/<target>/raylib_fai_shim.{dll,lib}
fai run -C . --no-daemon # JIT: loads the shim DLL, opens the example window
tools\build-exe.ps1      # AOT: fai build inside the MSVC environment, exe beside the DLL
```

`fai check`, `fai fmt` and `fai test` need no native artifacts.

### Generated code

`tools/rltool` is the generator, written in Fai. It reads the vendored
`third-party/raylib/raylib.h`, `tools/allowlist.txt` (the bound functions, by
area) and `tools/overrides.txt`, and writes the enumeration modules
(`src/Key.fai`, `src/LogType.fai`, …), `src/Config.fai`, the named colors of
`src/Color.fai`, one module per area (`src/Window.fai`, `src/Shapes.fai`, …),
`src/Raylib.fai` (the `Graphics` capability and its native instance) and the C
shim `shim/raylib_fai_shim_gen.c`:

```powershell
fai run -C . -p rltool --no-daemon -- gen          # rewrite what differs, then: fai fmt -C .
fai run -C . -p rltool --no-daemon -- gen --check  # writes nothing; `ok`, or one `error: drift: <path>` per stale file
```

A Fai program cannot set an exit code, so every `rltool` command ends with one
line, `ok` or `failed`.

## Layout

| Path | What |
|---|---|
| `src/Raylib.fai` | generated: the `Graphics` capability interface and its native instance |
| `src/<Area>.fai` | generated, one per area: the wrappers the instance calls |
| `src/Color.fai` | the `Color` type and its generated named colors |
| `src/<Enum>.fai` | generated enumeration unions (`Key`, `LogType`, …) and the `Config` flag set |
| `src/<Type>.fai` | the record types: `Vector2`, `Rectangle`, `Camera2d`, `Texture`, `Image`, `RenderTexture`, `NPatchInfo`, `Font` |
| `shim/raylib_fai_shim.h` | the hand-written half of the C shim: the export macro and the string and color helpers |
| `shim/raylib_fai_shim_gen.c` | the generated half: one export per bound function |
| `tools/` | `allowlist.txt`, `overrides.txt`, and the native build scripts (until they move into rltool) |
| `tools/rltool/` | the generator and tooling, a Fai workspace member |
| `examples/` | package executables (declared in `fai.toml`) |
| `tests/` | named test suites for the pure Fai side |
| `native/` | fetched and built artifacts; not committed |
| `SPEC.md` | the implementation specification |

## Using it from another package

This repository is a Fai package. Depend on it by Git URL and tag, then build a
runtime that carries the capability:

```toml
[dependencies]
raylib = { git = "<this repository>", version = "^0.1.0" }
```

```fai
import raylib.Raylib

public type AppRuntime = { console : Console, raylib : Raylib.Graphics }
let runtime = { console = stdConsole, raylib = Raylib.native }
```

A consumer still needs the native artifacts for its target: `tools\fetch-raylib.ps1`
and `tools\build-shim.ps1` inside a checkout of this package.
