# third_party/ — placeholder

**Empty by design, and intended to stay that way.**

Nothing third-party is vendored into this repository. The two mechanisms used
instead:

- **Build dependencies** (Pico SDK, TinyUSB, Arm toolchain) are fetched by
  `scripts/setup_toolchain.sh` at versions pinned in `scripts/lumen_env.sh`,
  with SHA-256 verification where an archive is downloaded.
- **Reference material** (datasheets, schematics, the vendor demo archive) is
  recorded in `docs/hardware/SOURCES.md` with URL, retrieval date and checksum,
  and downloaded on demand. Its licensing is generally unstated by the
  publishers, so redistributing it here would be both legally uncertain and
  unnecessary.

Two files in `firmware/` *are* derived from third-party source and carry
BSD-3-Clause notices accordingly — `hal/rgb_scanout.pio` and
`boards/lumen_rp2350_lcd_4.h`. See `THIRD_PARTY_LICENSES.md` §1.

If something genuinely must be vendored later (a FAT32 driver for sub-milestone
M0-F is the likely candidate), it goes in a subdirectory here with its licence
file intact, an entry in `THIRD_PARTY_LICENSES.md`, and an exclusion from the
project's strict warning set — `cmake/LumenWarnings.cmake` applies strict
warnings only to project-owned sources, precisely so that vendored code does not
have to be clean under them.

`.gitignore` excludes `third_party/vendor/` and `third_party/downloads/` for
scratch use.
