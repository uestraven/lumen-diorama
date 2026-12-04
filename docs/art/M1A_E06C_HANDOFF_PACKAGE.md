# E06-C Engineering Reference Archive — Package and Delivery Record

| | |
|---|---|
| Archive | `LUMEN_E06C_ART_HANDOFF.zip` |
| **Absolute path** | **`/home/paulcoh/workplace/lumen/art-archives/LUMEN_E06C_ART_HANDOFF.zip`** |
| **SHA-256** | **`3825da8eb5198581fb8cb48ccf2e0319edc6b70119ad6b479c8b59ae4f56cc29`** |
| **Exact size** | **2,727,391 bytes** |
| Files | **31**, every one checksummed |
| Built by | `tools/build_e06c_handoff.py` + `tools/art_handoff_lib.py` — **committed and deterministic** |
| Built from | `tools/e06c_survey.py` + `tools/e06c_diagrams.py`, reading the approved artwork read-only |

> **The checksum changed from the first build.** The original package
> (`1c452506c9b84022fe70f8b33af6db82c09c2d49cd3cececb5f30b639fd79165`, 30 files,
> 2,723,350 B) was **superseded** when `M1A_E06B_ARTWORK_PROVENANCE.md` was added
> under `butterfly_paused/`, so the art agent can see that the three static
> concepts are approved and the motion studies are pending. **The superseded
> package was never delivered**, so nothing downstream refers to the old digest.
> Use the digest above.

---

## 1. Delivery status — generated and validated; **NOT DELIVERED**

| State | Status | |
|---|---|---|
| **Package generated** | ✅ **DONE** | 31 files, 2,727,391 B |
| **Package validated** | ✅ **DONE** | clean extraction, all 30 listed checksums verified, zero unlisted members, `testzip()` clean, **byte-identical across two builds**. §3 |
| **Owner delivery** | ❌ **PENDING** | the archive is on the development host; the commands in §2 move it. **I cannot initiate a transfer to the owner's computer from here** |
| **Art-agent receipt** | ❌ **PENDING** | confirmed separately, after owner delivery |

> **The artistic commission must not begin.** Receipt is the gate, and neither
> receipt has been confirmed.

**No external upload was performed.** Amazon Drive, Artifactory and every other
external service were left untouched, per the owner's instruction.

---

## 2. Transferring it to the owner's computer

### The facts, discovered from this environment rather than assumed

| | |
|---|---|
| Development host | **`dev-dsk-paulcoh-2c-d8649f32.us-west-2.amazon.com`** |
| Account on that host | `paulcoh` |
| Platform | Amazon Linux 2 Cloud Desktop |
| `sshd` | **listening on port 22** (IPv4 and IPv6) |
| SSH client config present | `~/.ssh/config` and `~/.ssh/bastions-config` |
| Archive path | `/home/paulcoh/workplace/lumen/art-archives/LUMEN_E06C_ART_HANDOFF.zip` |

**The transfer must be initiated from the owner's computer**, not from here: a
Cloud Desktop generally cannot reach a laptop, and the laptop can reach it. If
the owner's machine needs Midway or Kerberos credentials for that SSH path, they
are the owner's to establish — **this document deliberately does not assert how
that is configured, because I cannot see it.**

### Ready to run, from the owner's computer

**`scp`:**

```bash
scp paulcoh@dev-dsk-paulcoh-2c-d8649f32.us-west-2.amazon.com:/home/paulcoh/workplace/lumen/art-archives/LUMEN_E06C_ART_HANDOFF.zip .
```

**`rsync`**, if the connection may drop — it resumes:

```bash
rsync -avP paulcoh@dev-dsk-paulcoh-2c-d8649f32.us-west-2.amazon.com:/home/paulcoh/workplace/lumen/art-archives/LUMEN_E06C_ART_HANDOFF.zip .
```

**Then verify, before opening it:**

```bash
sha256sum LUMEN_E06C_ART_HANDOFF.zip
# expect: 3825da8eb5198581fb8cb48ccf2e0319edc6b70119ad6b479c8b59ae4f56cc29
```

or in one step:

```bash
echo "3825da8eb5198581fb8cb48ccf2e0319edc6b70119ad6b479c8b59ae4f56cc29  LUMEN_E06C_ART_HANDOFF.zip" | sha256sum -c -
```

Expected output: `LUMEN_E06C_ART_HANDOFF.zip: OK`

**On Windows PowerShell**, if that is the owner's machine:

```powershell
scp paulcoh@dev-dsk-paulcoh-2c-d8649f32.us-west-2.amazon.com:/home/paulcoh/workplace/lumen/art-archives/LUMEN_E06C_ART_HANDOFF.zip .
(Get-FileHash LUMEN_E06C_ART_HANDOFF.zip -Algorithm SHA256).Hash.ToLower()
# expect: 3825da8eb5198581fb8cb48ccf2e0319edc6b70119ad6b479c8b59ae4f56cc29
```

### If SSH from the owner's machine is not available

Two options that still involve no external service, both needing the owner to
act:

1. **A browser-based file download from the Cloud Desktop session**, if the
   owner is already connected over NICE DCV — DCV offers file transfer from the
   remote session.
2. **Tell me to upload it**, naming the destination. I will not upload project
   material anywhere without that instruction.

### After it arrives

Report the result and I will update §1 — **owner delivery** first, then
**art-agent receipt** when the art agent confirms the same checksum. They are
tracked separately on purpose: the owner holding the file is not the art agent
holding it.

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
