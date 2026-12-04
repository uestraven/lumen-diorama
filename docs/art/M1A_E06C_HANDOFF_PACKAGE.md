# E06-C Engineering Reference Archive — Package and Delivery Record

| | |
|---|---|
| Archive | `LUMEN_E06C_ART_HANDOFF.zip` |
| **SHA-256** | **`1c452506c9b84022fe70f8b33af6db82c09c2d49cd3cececb5f30b639fd79165`** |
| Size | **2,723,350 bytes** (2,922,510 B uncompressed) |
| Files | **30**, every one checksummed |
| Built by | `tools/build_e06c_handoff.py` — **committed and deterministic** |
| Built from | `tools/e06c_survey.py` + `tools/e06c_diagrams.py`, reading the approved artwork read-only |

---

## 1. Delivery status — **NOT DELIVERED**

The brief requires four states tracked separately, and says plainly that *a
local repository path, commit reference or checksum alone does not constitute
delivery*. Tracked honestly:

| State | Status | |
|---|---|---|
| **Package generated** | ✅ **DONE** | 30 files, 2,723,350 B |
| **Package validated** | ✅ **DONE** | clean extraction to a temporary directory, all 29 listed checksums verified, zero unlisted members, `testzip()` clean. §3 |
| **Package delivered to owner** | ❌ **NOT DONE** | **I have no file-transfer channel to the owner from this session.** §2 |
| **Package received and verified by art agent** | ❌ **NOT CONFIRMED** | cannot be, until delivery happens |

> **The artistic commission must not begin.** Receipt has not been confirmed,
> and the brief makes that the gate.

### Two copies exist locally

| Path | Durability |
|---|---|
| `dist/LUMEN_E06C_ART_HANDOFF.zip` | **wiped by `scripts/package_release.sh`** — see §5 |
| `/home/paulcoh/workplace/lumen/art-archives/LUMEN_E06C_ART_HANDOFF.zip` | outside the repository, alongside the owner's existing review archives. Survives packaging |

Both are byte-identical and carry the SHA-256 above.

---

## 2. What delivery needs from the owner

I cannot complete this step alone, and saying otherwise would be the failure the
brief is guarding against. **The owner needs to choose a transfer mechanism.**

| Option | What it involves |
|---|---|
| **Collect it locally** | The owner copies it from `~/workplace/lumen/art-archives/`. No external service touches it |
| **Upload to Amazon Drive** | `drive.corp.amazon.com` over WebDAV. Internal, and it produces a link the art agent can fetch |
| **Upload to Artifactory** | Produces a viewer link and version history |
| **Something else** | The mechanism the previous E06-A and E06-B archives used, which is not recorded in this repository |

**The last two upload project material to an external service, so I will not do
either without explicit instruction.** Tell me which, and I will transfer it and
update the table in §1 with the result.

---

## 3. Validation performed

`python3 -I tools/build_e06c_handoff.py --validate`

| Check | Result |
|---|---|
| `zipfile.testzip()` — every member's CRC | **pass** |
| Clean extraction to an empty temporary directory | **pass** |
| Every file in `SHA256SUMS.txt` present after extraction | **pass**, 29 of 29 |
| Every extracted file's SHA-256 matches | **pass**, 29 of 29 |
| No member present but unlisted | **pass** (only `SHA256SUMS.txt` itself, which cannot list its own digest) |
| **Byte-reproducible** | **pass** — two consecutive builds compared with `cmp`: identical |

Reproducibility is deliberate: entries are written in sorted order with a fixed
1980-01-01 timestamp and fixed permissions, so **the published SHA-256 identifies
the source, not the build run** — the same property
`scripts/verify_reproducible.sh` establishes for the firmware.

---

## 4. Contents

Organised so the art agent can read it in order. `README.md` inside the archive
states that order.

### Top level

| | |
|---|---|
| `README.md` | how to read the archive, and the three things that will catch you out |
| `M1A_E06C_ART_PROMPT.md` | **the commission — the entry point** |
| `M1A_E06C_CONTRACT.md` | **the authoritative technical contract** |
| `COORDINATE_SYSTEM.md` | canvas, origin, rect convention, atlas layout, RGB565, staging bands, the two anchors |
| `SPRITE_FORMAT.md` | delivery format, frame order, and the pivot rule in full |
| `INVENTORY.md` | every file with its purpose |
| `SHA256SUMS.txt` | every file's digest |

### `artwork/`

| | |
|---|---|
| `background.png` | the **approved** Candidate B background, 480×480, **read-only** |

### `diagrams/`

| | |
|---|---|
| `annotated_sky_480.png` | open sky in green; **the sky-coloured river in red** |
| `annotated_corridors_480.png` | the three corridors, entry and exit openings, and the hard constraints as labels |
| `annotated_corridor_c1_3x.png` | C1 enlarged 3× |
| `annotated_clearance_c1_480.png` | altitude slack along C1 |
| `bird_scale_6x.png` | three sizes as **plain boxes**, with a flower head and a character |
| `README.md` | what each diagram shows, how it was produced, and the two classifier definitions that failed |

### `data/`

`survey.json`, `sky_spans.json`, `clearance_c1.json`, `open_sky_mask.pbm`,
`manifest_candidate_b.json` — every figure in the contract, machine-readable,
plus the approved manifest with all fourteen animated rectangles.

### `spec/`

`ASSET_SPEC.md`, `ANIMATION_SPEC.md` — the asset pipeline, manifest schema and
atlas conventions.

### `reference/`

| | |
|---|---|
| `REFERENCE_MOVING_OBJECTS.md` | the shared architecture |
| `REFERENCE_SHARED_RENDERER.md` | what the shared renderer does **and its limits**, including that occlusion is unimplemented |
| `REFERENCE_ENVIRONMENT_ACCEPTANCE.md` | what is accepted and locked |
| `REFERENCE_HARDWARE_12_ELEMENT.md` | the **complete** twelve-element hardware record |
| `REFERENCE_HARDWARE_14_ELEMENT_PARTIAL.md` | the **partial** fourteen-element record |
| `REFERENCE_WIND_STATE.md` | wind selects between authored sequences; it never deforms a frame |
| `REFERENCE_POWER_AND_TIME.md` | why nothing may depend on a valid RTC |

### `butterfly_paused/`

`M1A_E06B_CONTRACT.md`, `M1A_E06B_ART_PROMPT.md` — carried for continuity.
**Butterflies are paused by owner decision, preserved, not cancelled, and the
motion studies remain pending artistic approval — neither approved nor
rejected.**

---

## 5. The previous archive was destroyed, and how that is now prevented

**`dist/LUMEN_E06B_ART_HANDOFF.zip` no longer exists.** It was removed when
`scripts/package_release.sh` ran during the E06-B.1 release, because that script
wipes `dist/` by design and `.gitignore` excludes `dist/*` apart from a short
allow-list of text reports. The zip was never committed and had **no committed
generator**, so it could not be rebuilt.

**What was actually lost:** the packaged bytes. **What was not:** the contents.
Every source file in it is committed — `M1A_E06B_CONTRACT.md`,
`M1A_E06B_ART_PROMPT.md`, `assets/e06b_prep/*`, and the reference documents —
so the butterfly engineering references the brief requires preserving are
intact, and the copy delivered to the art agent is unaffected.

**Three changes stop this recurring:**

1. **The builder is committed** (`tools/build_e06c_handoff.py`), so the archive
   is a build product that can be regenerated byte for byte at any commit.
2. **It is deterministic**, so a regenerated archive has the same checksum as
   the delivered one — which is what makes regeneration an actual remedy rather
   than a replacement.
3. **A copy is kept outside the repository**, in
   `~/workplace/lumen/art-archives/`, where `package_release.sh` cannot reach
   it.

An E06-B archive can be rebuilt from its documented inventory on request. **Its
checksum would not match the delivered one**, because the original generator was
not committed and its exact file list and layout cannot be reproduced from the
documentation alone — so a rebuild would be an equivalent package, not the same
one. Worth knowing before anyone compares digests.

---

## 6. Regenerating this archive

```bash
python3 -I tools/e06c_survey.py        # every figure, from the approved artwork
python3 -I tools/e06c_diagrams.py      # every diagram
python3 -I tools/build_e06c_handoff.py # build, then validate
```

The survey and diagram scripts read the artwork **read-only** and write only
into `assets/e06c_prep/`. Re-running them must leave every figure in
`M1A_E06C_CONTRACT.md` unchanged; that is what makes the contract and the
pictures impossible to get out of step.
