# Getting started

raylib-fai is [raylib](https://github.com/raysan5/raylib) 6.2 for
[Fai](https://github.com/Krzysztof-Cieslak/fai) 0.1.x: a `Raylib.Graphics`
capability over a small C shim. This page takes you from a checkout to a
window, and then to using the package from your own project.

## Prerequisites

You need:

- `fai` 0.1.x on your `PATH` (the manifest pins `fai-version = "^0.1.0"`).
- `curl` and `tar` for the fetch step; both ship with Windows 10 and
  later, macOS and Linux. You also need `git` for Git dependencies (on
  Windows, install it; it does not ship with the system).
- A C toolchain for the shim and for `fai build`:
  - Windows: Visual Studio or Build Tools with the C++ toolchain for your
    architecture. No developer prompt is needed; `rltool` finds the
    installation itself.
  - macOS: Xcode's command line tools (`cc`).
  - Linux: `cc` plus the X11 and OpenGL development packages
    (`libx11-dev` and `libgl1-mesa-dev` on Debian and Ubuntu,
    `libX11-devel` and `mesa-libGL-devel` on Fedora).

See [platforms.md](platforms.md) for the per-target details.

## Build the native side once

The Fai sources need no native artifact to check or format, but running
anything — and `fai test` — loads the shim, so build it first:

```sh
fai run -C . -p rltool --no-daemon -- fetch   # official raylib into native/<target>/raylib
fai run -C . -p rltool --no-daemon -- build   # native/<target>/ holds the shim library
```

`fetch` checks the download against a pinned SHA-256 and against the
vendored `third-party/raylib/raylib.h`. Both commands end with `ok` or
`failed`; a Fai program cannot set an exit code.

## Run the examples

The three examples stay open until you close them:

```sh
fai run -C . --no-daemon --bin hello-world      # hello-world: a first window
fai run -C . --no-daemon --bin gallery          # showcase: six scenes, keys 1-6 or Left/Right switch
fai run -C . --no-daemon --bin probe            # prints: probe: 13 passed, 0 failed, then stays live
```

`gallery` is the tutorial: shapes, text and a UTF-8 font, images and
textures, input with the point buffer, a 2D camera with a shader, and
audio. `probe` is the diagnostic: thirteen crossing checks on screen
with live frame and input values. Verification proper is `fai test`
(971 tests, no window needed).

Or build executables (AOT) beside the shim and run them directly:

```sh
fai run -C . -p rltool --no-daemon -- exe gallery
fai run -C . -p rltool --no-daemon -- exe probe
```

On Linux the built executables need the shim on the library path, exactly
as `rltool exe` prints: run them with
`LD_LIBRARY_PATH=native/<target>` (for example
`native/aarch64-unknown-linux-gnu`). On Windows the executable finds the
DLL beside it.

## Use it from your own package

On `fai 0.1.0` the dependency form that runs is a local path. Clone this
repository beside yours, build its native side once (next paragraph),
and depend on the checkout:

```toml
[dependencies]
raylib = { path = "../raylib-fai", version = "^0.1.0" }
```

A Git dependency (`raylib = { git = "<this repository>", version = "^0.1.0" }`)
resolves and type-checks, but a program using the capability cannot run
yet: the shim loads from fai's source-cache copy of the package, that
copy is reset to the committed tree, and Fai v1 has no native build or
download step to place the built shim there. Use the path form until
that changes. Then build a runtime that carries the capability:

```fai
import raylib.Raylib

public type AppRuntime = { console : Console, raylib : Raylib.Graphics }
let runtime = { console = stdConsole, raylib = Raylib.native }

public main : AppRuntime -> Unit / { Console, Raylib.Graphics }
let main r =
  let _ = r.raylib.initWindow 800 450 "raylib-fai"
  let _ = r.raylib.setTargetFps 60
  go r 0
```

Your project still needs the native artifacts for its target. They live
inside the checkout, not in your project: change into the checkout
(`rltool` works from the working directory) and run the `fetch` and
`build` commands above once per target. The manifest's `[[platform]]`
blocks then resolve `raylib_fai_shim` from `native/<target>` for you.

## If something fails

- `could not load native library raylib_fai_shim`: the shim is not built
  for your target yet. Run the `fetch` and `build` commands above.
- `cannot find -lGL` or `-lX11` on Linux: the X11/OpenGL development
  packages are missing (see Prerequisites).
- The window opens but the process does not exit, or the driver is a
  virtual one (WSLg, a VM, Xvfb): use software rendering,
  `LIBGL_ALWAYS_SOFTWARE=1`. Hosted CI has no display at all; the
  examples are meant to be run where a display exists, and
  [platforms.md](platforms.md) explains the split.
- Audio checks do nothing: no audio device opened. The binding reports
  that through `isAudioDeviceReady`, and well-behaved programs skip audio
  work when it is false.
