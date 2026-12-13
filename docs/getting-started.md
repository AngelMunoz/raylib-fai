# Getting Started

`raylib-fai` binds [raylib](https://github.com/raysan5/raylib) 6.2 to [Fai](https://github.com/Krzysztof-Cieslak/fai) `0.1.x` as a `Raylib.Graphics` capability backed by a small C shim (`raylib_fai_shim`).

## Why you must build locally

Fai packages distribute **Fai source code**, not precompiled native binaries, and `fai 0.1.0` does not run custom C builds when fetching a dependency:

- `native/` is gitignored and built on your machine once per target (`rltool fetch` + `rltool build`).
- A `{ git = "..." }` dependency in `fai.toml` will typecheck (`fai check`), **but cannot run** because Fai loads `raylib_fai_shim` from its source cache where `native/` does not exist.
- Until Fai supports package-managed native build steps, **anyone building a project with `raylib-fai` must clone this repository locally, build the native artifacts once, and depend on it by local path**.

---

## Prerequisites

Install these before using `raylib-fai`:

- **`fai` `0.1.x`** on `PATH` (this package targets `fai-version = "^0.1.0"`).
- **`git`**, **`curl`**, and **`tar`** (`curl` and `tar` ship with Windows 10 1803+, macOS, and Linux).
- **A C toolchain** for compiling the shim and linking executables (`fai build`):
  - **Windows (`aarch64` / `x86_64`)**: Visual Studio or Visual Studio Build Tools with the C++ toolchain for your architecture (no Developer Command Prompt needed; `rltool` locates it with `vswhere.exe`).
  - **macOS (`aarch64` / `x86_64`)**: Xcode Command Line Tools (`xcode-select --install`).
  - **Linux (`aarch64` / `x86_64`)**: `cc` plus X11 and OpenGL development headers:
    - Debian / Ubuntu: `sudo apt install libx11-dev libgl1-mesa-dev`
    - Fedora: `sudo dnf install libX11-devel mesa-libGL-devel`

See [platforms.md](platforms.md) for target verification status and runtime library loading details.

---

## 1. Clone and build the native shim (once per machine)

Clone `raylib-fai` beside your project, download the pinned raylib 6.2 release, and compile the C shim:

```sh
git clone <repo-url> raylib-fai
cd raylib-fai

fai run -C . -p rltool --no-daemon -- fetch   # downloads raylib 6.2 into native/<target>/raylib
fai run -C . -p rltool --no-daemon -- build   # builds native/<target>/raylib_fai_shim.{dll|so|dylib}
```

`fetch` verifies the download against a pinned SHA-256 checksum and checks that its `include/raylib.h` matches `third-party/raylib/raylib.h`. Both commands end by printing `ok` or `failed`.

### Verify with the bundled examples

Each example opens a window and stays open until you press `Escape` or close the window:

```sh
fai run -C . --no-daemon --bin hello-world   # minimal window + text + rectangle
fai run -C . --no-daemon --bin gallery       # 6-scene showcase (keys 1-6 or Left/Right)
fai run -C . --no-daemon --bin probe         # 13 FFI crossing checks + live FPS/mouse/key
```

You can also run the pure test suite (requires the built shim, opens no window):

```sh
fai test -C . --locked --no-daemon
```

---

## 2. Use `raylib-fai` in your own Fai project

Suppose your project sits next to `raylib-fai`:

```text
workspace/
  raylib-fai/     # cloned and built above
  my-game/
    fai.toml
    src/Main.fai
```

### Configure `fai.toml`

Add `raylib-fai` as a path dependency in `my-game/fai.toml`:

```toml
manifest-version = 1

[package]
name = "my-game"
version = "0.1.0"
default-run = "my-game"
fai-version = "^0.1.0"

[dependencies]
raylib = { path = "../raylib-fai", version = "^0.1.0" }

[[bin]]
name = "my-game"
path = "src/Main.fai"
```

### Write `src/Main.fai`

Import the `raylib.*` modules you need, wire `Raylib.native` into your runtime record, and run your frame loop:

```fai
module Main

import raylib.Color
import raylib.Key
import raylib.LogType
import raylib.Raylib

public type AppRuntime = { console : Console, raylib : Raylib.Graphics }

let runtime = { console = stdConsole, raylib = Raylib.native }

loop : AppRuntime -> Int -> Unit / { Console, Raylib.Graphics }
let loop r frames =
  if r.raylib.windowShouldClose () then
    let _ = r.console.writeLine ("Closed after " ++ Int.toString frames ++ " frames")
    r.raylib.closeWindow ()
  else
    let _ = r.raylib.beginDrawing ()
    let _ = r.raylib.clearBackground Color.raywhite
    let _ = r.raylib.drawRectangle 24 64 240 24 Color.maroon
    let _ = r.raylib.drawText ("Frame " ++ Int.toString frames) 24 24 20 Color.black
    let _ = r.raylib.endDrawing ()
    loop r (frames + 1)

public main : AppRuntime -> Unit / { Console, Raylib.Graphics }
let main r =
  let _ = r.raylib.setTraceLogLevel LogType.Warning
  let _ = r.raylib.initWindow 800 450 "my-game"
  let _ = r.raylib.setTargetFps 60
  let _ = r.raylib.setExitKey Key.Escape
  loop r 0
```

Run it with:

```sh
fai run -C my-game --no-daemon
```

---

## 3. Building standalone executables (AOT)

`fai build` links your executable against `raylib_fai_shim`, so the built binary needs the shim library at runtime:

- **Windows**: `fai build` requires `link.exe` on `PATH` or inside a Visual Studio Developer Command Prompt. (Inside `raylib-fai` itself, `fai run -C . -p rltool --no-daemon -- exe <bin-name>` launches the Visual Studio environment automatically and places `<bin-name>.exe` next to `raylib_fai_shim.dll`.) When distributing your own `.exe`, copy `native/<target>/raylib_fai_shim.dll` next to your executable.
- **Linux**: run with `LD_LIBRARY_PATH=../raylib-fai/native/<target> ./my-game` (or ship `libraylib_fai_shim.so` alongside an RPATH/loader setup).
- **macOS**: the dylib's install name points to the build directory in `native/<target>/` (override with `DYLD_LIBRARY_PATH` when relocating).

---

## Troubleshooting

| Symptom | Cause & fix |
|---|---|
| `could not load native library raylib_fai_shim` | The shim has not been fetched/built for your host target yet. Run `fetch` and `build` in `raylib-fai`. |
| `FAI0003: program not found` (`link.exe`) | On Windows, run `fai build` from a Visual Studio Developer Prompt (or use `rltool exe` inside `raylib-fai`). |
| `cannot find -lGL` or `-lX11` | Install the X11 and OpenGL dev packages listed in Prerequisites. |
| Window hangs on exit in WSLg / VM / Xvfb | Run with `LIBGL_ALWAYS_SOFTWARE=1` to use software OpenGL. |
| Audio calls do nothing | No audio device was available (`isAudioDeviceReady ()` returned `false`). Always branch audio playback on that check. |
