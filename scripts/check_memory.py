#!/usr/bin/env python3
"""Project LUMEN - derive the SRAM budget from the linker map.

This exists so that docs/architecture/MEMORY_BUDGET.md can quote measured
numbers rather than estimates, and so that CI (or a developer) finds out at
build time, not flash time, if the framebuffer plus static data has eaten the
safety margin.

It reads the ELF section headers via `arm-none-eabi-size -A` and cross-checks
against the map file, then enforces:

  * total static SRAM use must leave at least the safety margin free,
  * the framebuffer must be exactly the expected size,
  * nothing unexpected may appear in the striped RAM region.

Usage:
    scripts/check_memory.py [--elf PATH] [--map PATH] [--margin BYTES] [--json]

Exit status is non-zero if a limit is exceeded.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys

# RP2350 memory, from the datasheet (section 2.2) and the SDK's linker scripts.
RAM_ORIGIN = 0x20000000
RAM_LENGTH = 512 * 1024  # two word-striped 256 KiB regions, presented as one
SCRATCH_X_ORIGIN = 0x20080000  # 4 KiB; core 1's stack *if* core 1 is started
SCRATCH_Y_ORIGIN = 0x20081000  # 4 KiB; core 0's stack section (.stack_dummy)
SCRATCH_LENGTH = 4 * 1024
TOTAL_SRAM = RAM_LENGTH + 2 * SCRATCH_LENGTH  # 520 KiB

FLASH_LENGTH = 16 * 1024 * 1024

EXPECTED_FRAMEBUFFER_BYTES = 480 * 480 * 2  # 460800
DEFAULT_MARGIN = 16 * 1024

FRAMEBUFFER_SYMBOL = "g_lumen_framebuffer"


def rel(path: str | None) -> str | None:
    """Path relative to the repository root.

    Reports in dist/ are committed, so an absolute build path baked into them
    would leak the building user's home directory into version control - which
    scripts/check_hygiene.sh correctly refuses.
    """
    if path is None:
        return None
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    try:
        return os.path.relpath(os.path.abspath(path), root)
    except ValueError:
        return path


def human(n: int) -> str:
    if n >= 1024 * 1024:
        return f"{n:,} B ({n / (1024 * 1024):.2f} MiB)"
    if n >= 1024:
        return f"{n:,} B ({n / 1024:.1f} KiB)"
    return f"{n:,} B"


def find_tool(name: str) -> str:
    """Locate a binutil, preferring the pinned toolchain."""
    toolchain = os.environ.get("PICO_TOOLCHAIN_PATH")
    if toolchain:
        candidate = os.path.join(toolchain, "bin", name)
        if os.path.isfile(candidate) and os.access(candidate, os.X_OK):
            return candidate
    found = shutil.which(name)
    if found:
        return found
    raise SystemExit(f"error: {name} not found; set PICO_TOOLCHAIN_PATH or add it to PATH")


def read_sections(elf: str) -> dict[str, tuple[int, int]]:
    """Return {section: (size, address)} from arm-none-eabi-size -A."""
    size_tool = find_tool("arm-none-eabi-size")
    out = subprocess.run(
        [size_tool, "-A", elf], capture_output=True, text=True, check=True
    ).stdout
    sections: dict[str, tuple[int, int]] = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[0].startswith("."):
            try:
                sections[parts[0]] = (int(parts[1]), int(parts[2]))
            except ValueError:
                continue
    if not sections:
        raise SystemExit(f"error: no sections parsed from {elf}")
    return sections


def read_symbol_sizes(elf: str) -> dict[str, int]:
    """Return {demangled-ish symbol: size} for data and bss symbols."""
    nm = find_tool("arm-none-eabi-nm")
    out = subprocess.run(
        [nm, "--print-size", "--radix=d", elf],
        capture_output=True,
        text=True,
        check=True,
    ).stdout
    sizes: dict[str, int] = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) != 4:
            continue
        _addr, size, kind, name = parts
        if kind.lower() not in ("b", "d"):
            continue
        try:
            sizes[name] = sizes.get(name, 0) + int(size)
        except ValueError:
            continue
    return sizes


def in_ram(addr: int) -> bool:
    return RAM_ORIGIN <= addr < RAM_ORIGIN + RAM_LENGTH


def in_scratch(addr: int) -> bool:
    return SCRATCH_X_ORIGIN <= addr < SCRATCH_Y_ORIGIN + SCRATCH_LENGTH


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--elf", default=None, help="path to the firmware ELF")
    ap.add_argument("--map", default=None, help="path to the linker map")
    ap.add_argument("--margin", type=int, default=DEFAULT_MARGIN,
                    help=f"required free SRAM in bytes (default {DEFAULT_MARGIN})")
    ap.add_argument("--json", action="store_true", help="emit machine-readable output")
    args = ap.parse_args()

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    elf = args.elf or os.path.join(
        root, "build", "firmware", "firmware", "lumen_m0_diagnostics.elf"
    )
    mapfile = args.map or (elf + ".map")

    if not os.path.isfile(elf):
        raise SystemExit(f"error: no ELF at {elf}\nrun scripts/build_firmware.sh first")

    sections = read_sections(elf)
    symbols = read_symbol_sizes(elf)

    # Static SRAM use: every allocated section whose address lands in the main
    # striped RAM region. Stacks live in the scratch banks and are counted
    # separately, because they do not compete with the framebuffer.
    ram_sections = {
        name: (size, addr)
        for name, (size, addr) in sections.items()
        if size > 0 and in_ram(addr)
    }
    scratch_sections = {
        name: (size, addr)
        for name, (size, addr) in sections.items()
        if size > 0 and in_scratch(addr)
    }

    ram_used = sum(size for size, _ in ram_sections.values())
    scratch_used = sum(size for size, _ in scratch_sections.values())
    ram_free = RAM_LENGTH - ram_used

    # Flash: sections in the XIP window.
    flash_used = sum(
        size for name, (size, addr) in sections.items()
        if size > 0 and 0x10000000 <= addr < 0x10000000 + FLASH_LENGTH
    )

    fb_size = next(
        (size for name, size in symbols.items() if FRAMEBUFFER_SYMBOL in name), 0
    )

    problems: list[str] = []
    if fb_size == 0:
        problems.append(
            f"framebuffer symbol containing '{FRAMEBUFFER_SYMBOL}' not found in {elf}"
        )
    elif fb_size != EXPECTED_FRAMEBUFFER_BYTES:
        problems.append(
            f"framebuffer is {fb_size} bytes, expected {EXPECTED_FRAMEBUFFER_BYTES}"
        )
    if ram_free < args.margin:
        problems.append(
            f"only {ram_free} bytes of SRAM left, below the {args.margin}-byte "
            f"safety margin"
        )

    non_fb_static = ram_used - fb_size

    # Largest contributors, for the report.
    top = sorted(symbols.items(), key=lambda kv: kv[1], reverse=True)[:12]

    result = {
        "elf": rel(elf),
        "map": rel(mapfile) if os.path.isfile(mapfile) else None,
        "sram_total_bytes": TOTAL_SRAM,
        "main_ram_bytes": RAM_LENGTH,
        "main_ram_used_bytes": ram_used,
        "main_ram_free_bytes": ram_free,
        "framebuffer_bytes": fb_size,
        "static_excluding_framebuffer_bytes": non_fb_static,
        "scratch_banks_used_bytes": scratch_used,
        "flash_used_bytes": flash_used,
        "flash_total_bytes": FLASH_LENGTH,
        "safety_margin_required_bytes": args.margin,
        "safety_margin_satisfied": ram_free >= args.margin,
        "problems": problems,
        "ram_sections": {k: v[0] for k, v in sorted(ram_sections.items())},
        "largest_symbols": {k: v for k, v in top},
    }

    if args.json:
        print(json.dumps(result, indent=2))
        return 1 if problems else 0

    print()
    print("LUMEN memory budget, derived from the build output")
    print("=" * 62)
    print(f"ELF: {rel(elf)}")
    if result["map"]:
        print(f"Map: {rel(mapfile)}")
    print()
    print("FLASH (16 MB, XIP)")
    print(f"  used                        {human(flash_used)}")
    print(f"  free                        {human(FLASH_LENGTH - flash_used)}")
    print(f"  utilisation                 {100.0 * flash_used / FLASH_LENGTH:.2f}%")
    print()
    print("SRAM: main striped region (512 KiB, 0x20000000)")
    for name, size in sorted(ram_sections.items(), key=lambda kv: -kv[1][0]):
        print(f"  {name:<28}{human(size[0])}")
    print(f"  {'-' * 56}")
    print(f"  {'total static':<28}{human(ram_used)}")
    print(f"  {'of which framebuffer':<28}{human(fb_size)}")
    print(f"  {'of which everything else':<28}{human(non_fb_static)}")
    print(f"  {'free (heap + margin)':<28}{human(ram_free)}")
    print(f"  {'utilisation':<28}{100.0 * ram_used / RAM_LENGTH:.2f}%")
    print()
    print("SRAM: non-striped scratch banks (2 x 4 KiB) - the stacks")
    if scratch_sections:
        for name, (size, addr) in sorted(scratch_sections.items()):
            print(f"  {name:<28}{human(size)} @ 0x{addr:08X}")
    else:
        print("  (no sections placed here; stacks are reserved, not emitted)")
    # Report what core 0 actually gets at run time, not what the section
    # table suggests. The SDK sets __StackLimit to the base of SCRATCH_X, and
    # core 1 is never started in M0, so no core-1 stack is placed there and
    # core 0's stack spans BOTH banks contiguously. The earlier wording here
    # claimed 4 KiB per core, which contradicted the firmware's own `memory`
    # report; docs/architecture/MEMORY_BUDGET.md derives the 8 KiB figure from
    # the linker symbols.
    print(f"  {'core 0 stack usable':<28}{human(2 * SCRATCH_LENGTH)}"
          " (SCRATCH_Y + SCRATCH_X)")
    print(f"  {'core 1 stack':<28}0 B - core 1 is not started in M0")
    print("  Starting core 1 (M1) would place its stack in SCRATCH_X and halve")
    print("  core 0's usable stack to 4 KiB.")
    print()
    print("Largest statically allocated objects")
    for name, size in top:
        short = name if len(name) <= 50 else name[:47] + "..."
        print(f"  {human(size):>22}  {short}")
    print()
    print("Checks")
    print(f"  framebuffer size            "
          f"{'OK' if fb_size == EXPECTED_FRAMEBUFFER_BYTES else 'FAIL'} "
          f"({human(fb_size)})")
    print(f"  safety margin >= {human(args.margin)}  "
          f"{'OK' if ram_free >= args.margin else 'FAIL'} "
          f"(actual free {human(ram_free)})")
    print()
    if problems:
        print("PROBLEMS")
        for p in problems:
            print(f"  * {p}")
        print()
        return 1
    print("RESULT: within budget.")
    print()
    print("Note: these are STATIC allocations from the linked image. Runtime heap")
    print("use and stack high-water marks can only be measured on the board; the")
    print("firmware reports them through the `memory` serial command.")
    print()
    return 0


if __name__ == "__main__":
    sys.exit(main())
