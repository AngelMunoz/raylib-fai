# Contributing

Thanks for working on raylib-fai. Read [SPEC.md](SPEC.md) before changing
anything: it holds the design decisions, the verified facts and the scope.
The short version of the workflow is below;
[docs/architecture.md](docs/architecture.md) explains how the pieces fit.

## Setup

You need `fai` 0.1.x, `git`, `curl`, `tar`, and a C toolchain for your
system — see [docs/getting-started.md](docs/getting-started.md) for the
per-system packages. Then build the native side once:

```sh
fai run -C . -p rltool --no-daemon -- fetch
fai run -C . -p rltool --no-daemon -- build
```

## Rules

- **Generated files are not edited.** The enumeration modules, the area
  modules, `src/Raylib.fai`, `src/Slots.fai` and
  `shim/raylib_fai_shim_gen.c` come from `tools/rltool`. Change
  `tools/allowlist.txt`, `tools/overrides.txt` or the tool, then
  regenerate with `fai run -C . -p rltool --no-daemon -- gen` and run
  `fai fmt -C .`.
- **Platform facts live in one place.** Anything that differs per target
  belongs in `tools/rltool/src/Native.fai` (dispatched by `Build.fai`) or
  behind a preprocessor guard in the shim. The binding and the rest of
  the tool stay platform-agnostic; do not add an operating-system check
  anywhere else. [docs/platforms.md](docs/platforms.md) describes the
  split.
- **New bindings get shown and probed.** Exercise a new wrapper in the
  `gallery` showcase or the `probe` where it fits, or list it in the
  README's "Left for you to exercise" table with the reason. The suites
  in `tests/` and `tools/rltool/tests/` are where behavior is verified.
- **Tests do not assume a host.** A test that names a Windows target
  builds it explicitly (a fake host and an explicit target triple); it
  never reads the machine it runs on. Path expectations go through
  `Native.join`, not literal separators.

## Before you submit

Run the full gate, on your system:

```sh
fai fmt --check -C . --locked --no-daemon
fai check -C . --locked --no-daemon
fai check -C tools/rltool --locked --no-daemon
fai test -C . --locked --no-daemon
fai run -C . -p rltool --locked --no-daemon -- gen --check
fai run -C . -p rltool --locked --no-daemon -- build
```

Then smoke the examples (they stay open; stop them yourself): `probe`
must print `probe: 13 passed, 0 failed` and keep running, and `gallery`
and `hello-world` must open and keep running, each also through
`rltool exe` for the AOT path. Write float literals with a decimal
point (`44.0`, never `44`) — an integer literal in a float argument
crosses the FFI wrong and can crash the native side.

If you verified a target that [docs/platforms.md](docs/platforms.md)
still lists as "written, not run", update that table and the status
notes in SPEC.md with the date and the system you ran on.

## Releasing

Releases are Git tags: `v<version>` at a commit whose full gate above
passes, with the version in `fai.toml` matching the tag. Consumers depend
on the tag (`version = "^0.1.0"`).

One tooling limit to know: `fai publish --plan` does not yet work for
this package. Its candidate validation runs the package's tests in a
snapshot of the tracked tree, and `native/` is fetched and built, never
tracked, so the tests cannot load `raylib_fai_shim` there
(`FAI6010: could not load native library`). Fai v1 has no
package-managed native build step (see `docs/PACKAGES.md` §22 of the
Fai repository: native prerequisites are explicit external inputs), so
until that changes, tag manually after the gate and verify a consumer
against the tag.

## Commits

Keep changes focused: one phase or one fix per commit, with the reason in
the message. Do not commit anything under `native/` — those artifacts are
fetched and built, never shipped in the repository.
