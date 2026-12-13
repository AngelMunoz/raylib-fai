# Platforms

One manifest serves the six targets of `fai 0.1.0`. Each target keeps its
native artifacts under `native/<target>/`, and `rltool fetch` installs the
official prebuilt raylib package for the target, pinned by SHA-256.

| Target | Status | Notes |
|---|---|---|
| `aarch64-pc-windows-msvc` | verified | Reference target. Shim built through Visual Studio; executables find the DLL beside them. |
| `aarch64-unknown-linux-gnu` | verified | FedoraLinux-45 (WSL2, aarch64): fetch, `cc` shim build, `fai test` and proofs/gallery on both run paths. Needs `libX11-devel` and `mesa-libGL-devel` (Fedora) or `libx11-dev` and `libgl1-mesa-dev` (Debian/Ubuntu). Built executables run with `LD_LIBRARY_PATH=native/aarch64-unknown-linux-gnu`. |
| `x86_64-pc-windows-msvc` | written, not run | Package pinned and layout checked; build written through the x64 Visual Studio toolchain. |
| `x86_64-unknown-linux-gnu` | written, not run | Same `cc` line as ARM64 Linux. |
| `aarch64-apple-darwin` | written, not run | `cc` with raylib's framework line; executables load the dylib from the folder it was built in. |
| `x86_64-apple-darwin` | written, not run | Same as ARM64 macOS. |

"Verified" means the whole chain ran on that system: `rltool fetch`,
`rltool build`, `fai test`, and the proofs and gallery examples through
both the JIT (`fai run`) and AOT (`rltool exe`) paths. "Written, not run"
means the commands, pins and manifest blocks exist and are unit-tested
against fakes, but nobody has executed them on that system yet. Reports
from those systems are welcome; the commands to run are in
[getting-started.md](getting-started.md).

## How the platform split works

Nothing outside the tool knows which system it is on:

- `tools/rltool/src/Native.fai` holds every target fact: the system kind
  (MSVC, Apple, Linux), library file names, link lines, archive names and
  hashes, and how a built executable finds the shim.
- `tools/rltool/src/Build.fai` dispatches on that: a Visual Studio batch
  under MSVC, a direct `cc` call elsewhere.
- `fai.toml` declares one `[[platform]]` block per target with its
  `native/<target>` library directory.
- The binding itself (`src/`) is generated from `raylib.h` and contains no
  operating-system code.

## Displays, drivers and CI

The test suites (`fai test`) never open a window: they check pure Fai
values, generated tables and record shapes. They do load the shim library,
so CI builds it first and then tests without a display.

The examples (`probe`, `gallery`, `hello-world`) do open windows and
stay open until closed. Run them where a display exists. Two
environment notes:

- Virtual displays (WSLg, VMs, Xvfb) report a monitor refresh rate of 0
  and may refuse window resizes; the examples accept both.
- Some virtual GL drivers (notably Mesa on D3D12 under WSLg) stall or
  abort while tearing the context down after the checks have passed.
  `LIBGL_ALWAYS_SOFTWARE=1` selects software rendering and exits
  cleanly; it is also what a virtual-framebuffer CI lane would use.
