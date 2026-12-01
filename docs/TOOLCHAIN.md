# Toolchain and Build Guide

Everything needed to build LUMEN from a clean machine.

---

## 1. Pinned versions

All pinned in `scripts/lumen_env.sh`, which is the single place to change one.

| Component | Version | Verified by |
|---|---|---|
| Arm GNU Toolchain | 14.2.Rel1 (GCC 14.2.1, binutils 2.43.1) | SHA-256 `62a63b98…78823` |
| Raspberry Pi Pico SDK | tag 2.3.1, commit `079c6f39` | git tag |
| TinyUSB (SDK submodule) | `86ad6e56` | git submodule |
| CMake | ≥ 3.20 | `verify_deps.sh` |
| Ninja | any recent | `verify_deps.sh` |
| Python | ≥ 3.8 | `verify_deps.sh` |
| Host C++ | real C++17 — probed, not assumed | `verify_deps.sh` compiles a snippet |

Licences and the full source inventory: `docs/hardware/SOURCES.md`.

---

## 2. Host requirements

`git`, `curl`, `tar`, `sha256sum`, CMake ≥ 3.20, Ninja, Python ≥ 3.8, and a host
C++ compiler with working C++17.

**The host compiler matters.** Amazon Linux 2 ships GCC 7.3, which accepts
`-std=c++17` but does not implement enough of it. `verify_deps.sh` compiles an
`if constexpr` snippet rather than trusting the version string, and
`lumen_env.sh` prefers `gcc-16` when it is present.

### Tested platforms

| Platform | Status |
|---|---|
| Linux x86_64, Amazon Linux 2 (glibc 2.26) | **Tested.** Everything builds; all tests pass. Needs the glibc workaround in §6. |
| Linux x86_64, glibc ≥ 2.27 | **Expected to work**, no workaround needed. Untested. |
| macOS (Apple Silicon or Intel) | **Untested.** Should work by changing `LUMEN_ARM_TOOLCHAIN_URL` and its checksum to the macOS build. Not claimed. |
| Windows | Not attempted. |

---

## 3. Installation

```bash
scripts/setup_toolchain.sh
```

Downloads the Arm toolchain (≈150 MB), **verifies its SHA-256 and refuses to
install on a mismatch**, extracts it, clones the Pico SDK at the pinned tag, and
initialises the TinyUSB submodule.

Idempotent — safe to re-run; already-installed components are verified and
skipped.

Default install location is `$HOME/.lumen-toolchain`, overridable with
`LUMEN_TOOLCHAIN_DIR`. Nothing is installed system-wide and no root is needed.

Then:

```bash
scripts/verify_deps.sh
```

This prints every dependency's exact version and exits non-zero if anything is
missing or too old. It checks more than it looks: it compiles a C++17 snippet, it
tests `arm-none-eabi-ld` separately from the compiler driver (because the driver
can run while the linker cannot — see §6), it links a Cortex-M33 test program,
and it confirms the toolchain actually has a C library. Homebrew's
`arm-none-eabi-gcc`, for instance, ships **without** newlib, which would fail
much later and confusingly.

---

## 4. Building

```bash
scripts/run_tests.sh              # host tests
scripts/run_tests.sh --asan       # and under ASan + UBSan + LSan
scripts/build_firmware.sh         # release firmware
scripts/build_firmware.sh --debug # -O0 with symbols
scripts/build_firmware.sh --clean # discard the build tree first
scripts/package_release.sh        # assemble dist/
```

Or with CMake directly:

```bash
source scripts/lumen_env.sh
cmake --preset host      && cmake --build --preset host      && ctest --preset host
cmake --preset firmware  && cmake --build --preset firmware
```

### Presets

| Preset | Target | Notes |
|---|---|---|
| `host` | engine + tests | RelWithDebInfo, `-Werror` |
| `host-asan` | engine + tests | Debug, ASan + UBSan |
| `firmware` | `lumen_m0_diagnostics` | Release, Cortex-M33 |
| `firmware-debug` | same | `-O0 -g` |

### Outputs

In `build/firmware/firmware/`:

| File | What |
|---|---|
| `lumen-m0.uf2` | **The artifact to flash** |
| `lumen_m0_diagnostics.elf` | With symbols, for debugging |
| `lumen_m0_diagnostics.elf.map` | Linker map — the memory budget evidence |
| `lumen_m0_diagnostics.dis` | Disassembly |
| `lumen_m0_diagnostics.{bin,hex}` | Alternative formats |

---

## 5. Verification

```bash
scripts/report_size.sh           # sections, memory budget, checksums
scripts/check_memory.py          # SRAM budget; fails if the margin is breached
scripts/check_memory.py --json   # machine-readable
scripts/verify_reproducible.sh   # two clean builds, compared byte for byte
scripts/check_hygiene.sh         # absolute paths, secrets, build output, licences
```

`check_memory.py` is worth running after any change that adds static data: it
exits non-zero if free SRAM drops below the 16 KiB safety margin, so the problem
surfaces at build time rather than at flash time.

---

## 6. The glibc workaround

**Only relevant on hosts with glibc older than 2.27.** Skip this if
`verify_deps.sh` is happy.

Arm publishes the toolchain linked against glibc 2.27+. On an older host the
*compiler driver* runs fine, but the binaries it execs — `ld`, `as`, `cc1` —
fail:

```
ld: /lib64/libc.so.6: version `GLIBC_2.27' not found
```

The failure appears partway through a build, which makes it look like a project
problem rather than an environment one.

`setup_toolchain.sh` detects this and invokes:

```bash
scripts/patch_toolchain_glibc.sh <toolchain-root> <newer-glibc-lib-dir>
```

which retargets the toolchain's **host** binaries at a newer glibc already
present on the machine (Homebrew's, typically), using `patchelf`. It then proves
it worked by compiling and linking a Cortex-M33 test program rather than
assuming.

**This affects only which loader the host compiler runs under. The generated ARM
code is unaffected**, and `verify_reproducible.sh` confirms the output is
byte-identical across clean builds.

Alternatives, if you would rather not patch: build on a host with glibc ≥ 2.27,
build in a container, or pin an older Arm toolchain release (11.x and earlier
were built against glibc 2.17) by changing `LUMEN_ARM_TOOLCHAIN_*` in
`lumen_env.sh` — remembering to update the checksum.

---

## 7. Troubleshooting

| Symptom | Cause and fix |
|---|---|
| `GLIBC_2.27' not found` | §6. |
| `TinyUSB submodule has not been initialized` | `scripts/setup_toolchain.sh`. Do **not** ignore this: the build would otherwise succeed and produce firmware with no USB serial console at all. `build_firmware.sh` refuses to proceed in this state. |
| `Pico SDK ... not found` | Set `PICO_SDK_PATH`, or run `setup_toolchain.sh`. |
| Host build fails with C++17 errors | Host compiler too old. `verify_deps.sh` will say so. Install `gcc-16` or any GCC ≥ 9 / Clang ≥ 10. |
| `designated initializers only available with -std=c++20` | A stale `rgb_scanout.pio.h`. `build_firmware.sh --clean`. The include is wrapped in a diagnostic pragma because pioasm emits C-style initializers. |
| `error: static assertion failed: the hsync clock divider...` | Someone changed the system clock or the pixel clock to a combination the PIO's 16.8 divider cannot represent exactly. Intentional guard — see `display_timing.h`. |
| `check_memory.py` fails the margin | Static data grew past the budget. Its output lists the largest objects. |
| Checksum mismatch during setup | Either a corrupted download, or the pin in `lumen_env.sh` is stale. Verify before changing the pin. |
| `cannot find entry symbol _start` during `verify_deps.sh` | Expected and harmless — the test program is linked with `-nostdlib`. |

---

## 8. Adding a dependency

Bar is high, for a reason: every dependency is something that must still build
in five years for a project meant to run for weeks at a time unattended.

1. Does it need to exist? The test harness is 150 lines of header rather than a
   vendored GoogleTest because that trade was worth making.
2. Can it be a build-time tool rather than a runtime dependency?
3. Pin it in `scripts/lumen_env.sh` with a checksum or a commit hash.
4. Record it in `docs/hardware/SOURCES.md` with URL, date, checksum and licence.
5. Add its licence to `THIRD_PARTY_LICENSES.md`.
6. Check it in `scripts/verify_deps.sh`.
7. If it lands in `engine/`, it must not pull in Pico SDK headers — that would
   break the host tests for everything.
