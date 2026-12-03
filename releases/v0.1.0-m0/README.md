# v0.1.0-m0 — the accepted M0 artifact

**This directory is an archive. Do not modify anything in it.**

The firmware in here is the exact binary the owner physically accepted on
2026-12-03, byte for byte. It is committed rather than left in `dist/`, because
`dist/` is build output and `scripts/package_release.sh` wipes it — and an
accepted artifact has to outlive that, without depending on a future rebuild
reproducing it.

| | |
|---|---|
| File | `lumen-m0.uf2` |
| Size | 243,712 bytes |
| **SHA-256** | `605913cb5873e3ddd201fcf446dc83e6c6ba3f00b69828a65e42911cd4299fca` |
| Build commit | `6ecf1b388cb8f889627be673a0eabac92158e5bb` |
| Closure commit | `8b30a3f09b343ab0a83e351b9229f19957bc94fb` |
| Release tag | `v0.1.0-m0` → the closure commit |
| Milestone | **M0 COMPLETE, Gate B PASSED** |

## Verify it

```bash
sha256sum -c SHA256SUMS.txt          # covers the build artifacts
sha256sum lumen-m0.uf2               # must be 605913cb…f30b
```

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

## Provenance, as verified at archival

- The tag `v0.1.0-m0` resolves to the closure commit `8b30a3f`.
- The build commit `6ecf1b38` is an ancestor of that tag.
- The ELF embeds `6ecf1b388cb8`, matching `BUILD_METADATA.txt`.
- The checksum matches `SHA256SUMS.txt`.

The tag is **later** than the build commit on purpose: rebuilding to make them
coincide would embed a different commit string and produce a different, equally
valid, but **unaccepted** binary. The firmware reports `6ecf1b388cb8` over
serial, and that is the only commit an owner's diagnostic log can be traced to.

## Reproducing it

```bash
git checkout 6ecf1b388cb8
scripts/package_release.sh          # builds clean; an incremental build may not match (R22)
```

Byte-identical across two independent clean builds at archival time.

## What it contains

The M0 production baseline, selected automatically at boot: 150 MHz rated,
15 MHz pixel clock (divider 5, integer), ~57.726 Hz refresh, one native
480 × 480 RGB565 framebuffer, complete-region staged rendering with an
11,520-byte staging band, beam-aware commits, 30 FPS provisional target.

Full record: `docs/milestones/M0_FINAL_REPORT.md`.
