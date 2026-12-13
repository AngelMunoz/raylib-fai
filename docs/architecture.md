# Architecture

The full design record is [SPEC.md](../SPEC.md). This page is the short
version: where things live, what is generated, and how a raylib function
becomes a Fai call.

## The pieces

| Part | Where | What it does |
|---|---|---|
| Capability | `src/Raylib.fai` (generated) | The `Raylib.Graphics` interface every program uses, and its native instance. |
| Area modules | `src/Window.fai`, `src/Shapes.fai`, … (generated) | One module per raylib area: a `foreign` declaration and a typed wrapper per function. |
| Types | `src/Vector2.fai`, `src/Image.fai`, … (hand-written) | raylib structs as Fai records. A pointer field is an `Int` holding the address. |
| Extras | `src/Extras.fai`, `shim/raylib_fai_shim_extras.c` (hand-written) | What the generated ABI cannot express: UTF-8 codepoint lists, typed shader uniforms, texture updates from an `Image`, the dropped-file list, a growable point buffer, `traceLog`, a 3x3 kernel. |
| Shim | `shim/raylib_fai_shim_gen.c` (generated), `shim/raylib_fai_shim.h` (hand-written) | One C export per bound function. Structs cross as leaf fields; results land in per-type slots the wrappers read back. raylib is linked into the shim statically. |
| Tool | `tools/rltool` | The generator plus the `fetch`, `build` and `exe` native commands, written in Fai. |

## How a function crosses

For `GetMonitorPosition` the generator produces one C export
(`fai_rl_get_monitor_position`), one `foreign` in the area module, one
wrapper that converts Fai values to the C ABI and reads the result slot,
one interface member and one instance member in `src/Raylib.fai`.
Enumerations become typed unions (`Key`, `LogType`, …), flag sets become
opaque sets (`Config`, `Gesture`), colors cross as one packed
`0xRRGGBBAA` integer, and strings cross as a pointer and length that the
shim copies into a NUL-terminated buffer for the call.

Functions that return several things return one record
(`loadImageAnim`, `checkCollisionLines`). A function that rewrites an
image or a wave works on a copy, so the value you passed stays valid;
unload both.

## Adding or changing a binding

Bindings come from three committed inputs: the vendored
`third-party/raylib/raylib.h`, `tools/allowlist.txt` (the bound functions,
by area) and `tools/overrides.txt` (what the header cannot say). To bind
another function:

1. Add its name to the right area in `tools/allowlist.txt`, and an
   override line if the header declaration needs one.
2. Regenerate: `fai run -C . -p rltool --no-daemon -- gen`, then
   `fai fmt -C .`.
3. Show the new wrapper in the gallery or probe where it fits, and
   re-run the verification below.

Never edit a generated file. `rltool gen --check` fails when a generated
file and its inputs disagree.

What cannot cross the FFI of `fai 0.1.0` at all — byte buffers, callbacks,
raw pointers — is listed in the README's "Not bound" table, with the
extras that cover the practical cases.

## Verification

The gate for any change is:

```sh
fai fmt --check -C . --locked --no-daemon
fai check -C . --locked --no-daemon
fai check -C tools/rltool --locked --no-daemon
fai test -C . --locked --no-daemon
fai run -C . -p rltool --locked --no-daemon -- gen --check
fai run -C . -p rltool --locked --no-daemon -- build
```

Then smoke the examples, which stay open by design: start
`fai run -C . --no-daemon --bin probe`, confirm it prints
`probe: 13 passed, 0 failed` and keeps running, and stop it; do the
same with `--bin gallery` and `--bin hello-world` (through `rltool exe`
for the AOT path). The examples are interactive showcase and probe
programs, not test runners — the suites above are the verification.
Platform status per target is in [platforms.md](platforms.md).
