# v0.2.0-m1a-static — the owner-validated M1-A static comparison build

**This is the exact firmware the owner flashed and validated on 2026-12-03.**
Archived because `dist/` is build output and `scripts/package_release.sh` wipes
it; a validated artifact must outlive that without depending on a future
rebuild reproducing it.

| | |
|---|---|
| Artifact | `lumen-m0.uf2`, **2,221,568 bytes** |
| SHA-256 | `3c2056e5c89bb97e8fe7f98b51c327a121aeb97e3a3f83a3a69ea0ed1f93bfae` |
| Built from | `b51538778e8161903610ceef80254a5f3880bea0` (`b51538778e81` read back from the ELF) |
| Tag | `v0.2.0-m1a-static` → `e6599af78ddbfd3f00cd8ca195f7904fb95b20ba`, the commit *after* the build commit |
| Owner result | Candidates A, B and C all **perfectly stable**; ten-character benchmark **smooth and stable** |
| Validation record | `docs/milestones/M1A_PHYSICAL_VALIDATION.md` |

Verify before flashing:

```bash
sha256sum -c SHA256SUMS_ARCHIVE.txt
```

## What is in this directory

| File | What it is |
|---|---|
| `lumen-m0.uf2` | the validated firmware |
| `SHA256SUMS_ARCHIVE.txt` | checksums of **exactly the files in this directory**; `sha256sum -c` passes |
| `SHA256SUMS_dist.txt` | the full build manifest as produced by the packager, listing intermediates (`.elf`, `.map`, …) that are **not** archived. Kept for provenance; `sha256sum -c` on it will report those as missing, which is expected |
| `BUILD_METADATA.txt` | commit, toolchain versions, SDK tag, build configuration |
| `MEMORY_BUDGET.txt`, `memory_budget.json`, `SIZE_REPORT.txt` | the static memory and size analysis of this build |
| `RELEASE_NOTES_v0.2.0-m1a-static.md` | the release notes, **with the M0 checksum corrected** (see below) |
| `TAG_MESSAGE_v0.2.0-m1a-static.txt` | the tag message **exactly as published**, extracted from the tag object — so it still contains the erratum. An archive holds what shipped, not what we wish had shipped |
| `README.md` | this file. Deliberately **not** in either manifest — it is commentary on the archive and may be annotated later, as it has been; the artifacts it describes may not |

Two manifests exist because one checksum file cannot both describe the full
build and verify cleanly against a partial archive. The previous archive
(`releases/v0.1.0-m0/`) shipped only the full manifest, and `sha256sum -c`
against it reported five missing intermediates — correct behaviour that reads
like a failure. Both archives now carry an archive-local manifest as well.

## Erratum in the published tag message

**The published tag message for `v0.2.0-m1a-static` abbreviates the archived M0
checksum wrongly.** It says the M0 artifact "still checksums to
`605913cb…f30b`". The true value is

```
605913cb5873e3ddd201fcf446dc83e6c6ba3f00b69828a65e42911cd4299fca
```

— it ends `d4299fca`, not `f30b`. The owner caught it.

**The tag is not being rewritten.** It is published, and rewriting a published
tag is worse than carrying a documented erratum: anyone who already fetched it
would silently hold a different object under the same name. The abbreviation is
corrected in every file in the repository, including
`RELEASE_NOTES_v0.2.0-m1a-static.md` in this directory, and this note records
that the tag object itself still carries the error.

The M0 artifact was never in doubt and was never touched. It was re-verified in
full on 2026-12-03 and matches its manifest exactly.

Full-length checksums are now used everywhere in this project rather than
abbreviations. A wrong abbreviation looks like a checksum and survives review;
a wrong full hash does not.

## What this build is, and is not

It is **three preliminary backgrounds in one firmware**, selected over serial
with `cand a | b | c`, each composed once through the staging band and then held
indefinitely. Nothing is drawn over the artwork.

It is **not** an artistic selection and **not** approved artwork. All three
backgrounds were BOX-resampled from generated source illustrations rather than
authored at target resolution, so the strict native-authorship requirement is
not met; they were accepted for physical comparison only. No characters, water
animation, smoke or occlusion masks were supplied, and none were fabricated.

The owner's preliminary preference is **Candidate B**. The final artistic
selection is **pending**.

**Nothing in `releases/` is modified by later work.**
