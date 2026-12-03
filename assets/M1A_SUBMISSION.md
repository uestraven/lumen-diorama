# M1-A artwork submission — provenance record

**The submission as received, with checksums. Nothing in `m1a_review/` is
modified by this project.**

> **Checksums here are full-length, deliberately.** An abbreviated hash cannot
> be verified by reading it, and abbreviating one is how a wrong value survives:
> the M0 archive carried `605913cb…f30b` through several documents before anyone
> noticed the real value ends `d4299fca`. Full value or nothing.

| | |
|---|---|
| Archive | `LUMEN_M1A_background_review.zip` |
| Archive size | 14,355,965 bytes |
| Archive SHA-256 | `10098c50a244bf59b1decf7543fbf6613458d71e071d01dd4014067c88c75795` |
| Extracted to | `assets/m1a_review/` (20 files) |
| Status | **Preliminary. Accepted for physical comparison only.** |

## Acceptance caveats, as declared by the art agent

From `m1a_review/README.md`, recorded here because it qualifies everything
below:

- The three backgrounds were **BOX-resampled** from independently generated
  1254×1254 source illustrations, not authored at their target resolutions.
- Candidate A was then reduced to a 256-colour indexed palette by median cut,
  without dithering.
- **The strict native-authorship requirement is NOT met.**
- No characters, water phases, occlusion masks or integration manifest were
  supplied.
- `preliminary_regions.json` holds coordinate **estimates**, not validated
  navigation data.
- Candidate A's chimney has ~19 logical rows of clearance against a suggested
  20.

## Files as received

| File | Bytes | SHA-256 |
|---|---:|---|
| `README.md` | 3,089 | `1dcd02cfceef799cfffe8b6dd53243bcd3ee26196b1e9a89d9a45c389a7ec6f9` |
| `assets/candidate_a/background.png` | 50,852 | `dcc395e72332987d1852b2bc0ae2f0cd51781a0568b1fe680fb88e8cc38d2999` |
| `assets/candidate_b/background.png` | 510,193 | `3ec4cc3ad187f227c6a9bcf515cfe7995ee6155c92bc05b91fcc6c577f9709c1` |
| `assets/candidate_c/background.png` | 475,953 | `396fd8a5e220edc3c86ed02abca835a36477cec05de14740f185304cd99fbb06` |
| `checks.json` | 859 | `74a52935f597e81c3d726715598ae2c9c704a775c803ef5e9bba91e42774081b` |
| `preliminary_regions.json` | 5,904 | `1a9bf1cdcae438f1678408861be773ea72449de57bef7bb6086e0e83f4e1f84d` |
| `previews/A_RGB565_480.png` | 130,856 | `b428fb1eba7eaf6e603ba55afc820b82be39cf09db08242f864f97e881929cc1` |
| `previews/A_nearest_960.png` | 189,752 | `63429554b7c835b2ee45dcdea4aa389214e77e46e5a5cdb718049fcc31db1770` |
| `previews/A_preliminary_regions.png` | 161,000 | `c0b383cc223265cf4cd562a145237d7adabfacdf7a78b8ad62d01400738b33bc` |
| `previews/B_RGB565_480.png` | 366,058 | `446fb59cb60f95fb3b3a472d17826d2e747ef110e913f8376cc54b01d49d67cd` |
| `previews/B_nearest_960.png` | 677,446 | `3e8df08e639201b21b3e987c1a3954a056e46534863776f098e4821c570d474a` |
| `previews/B_preliminary_regions.png` | 507,871 | `adc099c62188a78c54e7167f0c324b8ac3ad0dc520bc5d531cfd53392e83d9b5` |
| `previews/C_RGB565_480.png` | 333,196 | `71801be0d5b020c90905b975313e7bb7edf7caa7906189a58b1b7281f62d9a9d` |
| `previews/C_nearest_960.png` | 642,476 | `baad530e944bc503a0586bff580ab85d642db00c7739a872b86f05b5d23e1e9f` |
| `previews/C_preliminary_regions.png` | 474,929 | `6f55f5ef0ebf5b36047dc1693af8d0ed497009455ac4eaa4530b3c78902a019b` |
| `previews/comparison_480.png` | 1,198,200 | `9dc34ce49bf4336a729e0d45edf88383ddfff0ab87b2c1979c0af6699cb565ae` |
| `previews/comparison_RGB565.png` | 864,293 | `5ae90f13ce30986f075572b7a3355ab6207ccf38e5a0be26eb3b544792ebea87` |
| `sources/candidate_a_generated_source.png` | 2,549,338 | `afe5a83007758f00735b983a7d132fd8330542e8cda0fae7d1da2e4ffdd39fc9` |
| `sources/candidate_b_generated_source.png` | 2,802,157 | `22b816403e80ce7913f0e1564add4c74937d331c04db5f2f01500bacc3ea7653` |
| `sources/candidate_c_generated_source.png` | 2,509,075 | `0006e4ed10b35a5df34178ea4c911e68b11ca40665301ff5a968551b7053e8a5` |

## What the project's importer measured, independently

`tools/asset_import.py` was run against all three backgrounds. Every figure
the art agent reported was reproduced exactly.

| Candidate | Dimensions | PNG type | Distinct RGB565 | Opaque | Agreed with submission |
|---|---|---|---:|---|---|
| A | 240 × 240 | indexed (3) | 250 | yes | ✓ |
| B | 480 × 480 | RGB (2) | 15,870 | yes | ✓ |
| C | 480 × 480 | RGB (2) | 15,168 | yes | ✓ |

No pixel of the magenta transparency key (`0xF81F`) appears in any of the
three, so none of them can be misread as containing transparent regions.

## Conversion cross-check

`asset_import.py compare` was run against the art agent's own RGB565
simulations — our conversion of the source against their rendering of it:

| Candidate | Pixels compared | Identical | Verdict |
|---|---:|---:|---|
| A (at 2×) | 230,400 | **230,400 (100%)** | IDENTICAL |
| B | 230,400 | **230,400 (100%)** | IDENTICAL |
| C | 230,400 | **230,400 (100%)** | IDENTICAL |

**What the owner approved in the previews is byte-for-byte what goes into
flash.** No material conversion difference exists. Both sides truncate the low
bits and expand back by bit replication, which is also what
`engine/include/lumen/color.h` does.

## Generated assets

Produced at build time from the manifests; not committed, because a derived
artefact in git goes stale silently.

| Candidate | Format | Authored | Scale | Payload | Blob | Palette | Blob SHA-256 |
|---|---|---|---|---:|---:|---:|---|
| A | indexed8 | 240×240 | 2× | 57,600 | 57,608 | 251 | `182e1e9e9d2a6f0a72e177af4d7b83b3a4d9d06a57de6da7697dbe2dbc75260f` |
| B | rgb565 | 480×480 | 1× | 460,800 | 460,808 | — | `44baa134d694edf56b2e7f1c0f1d9156e185d54403890bf96464faa89b74075d` |
| C | rgb565 | 480×480 | 1× | 460,800 | 460,808 | — | `d21d6c0ca6834f91f296442f349f66002de3fb424cdbd1745215a24dc3c552d8` |

Each asset's recorded offset is 8 bytes — the blob header is included in the
offset deliberately, so the firmware indexes the linked symbol directly and
cannot get the header arithmetic wrong.

## Reproducing the conversion

```bash
for c in a b c; do
  python3 -I tools/asset_import.py validate assets/manifest_candidate_$c.json
  python3 -I tools/asset_import.py build    assets/manifest_candidate_$c.json \
      --out assets/generated/candidate_$c
done
```

The firmware build runs this automatically, so every build re-validates the
artwork against `docs/art/M1A_ASSET_SPEC.md` rather than trusting that someone
did.
