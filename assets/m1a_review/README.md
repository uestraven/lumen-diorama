# LUMEN — M1-A clean background review (A01 / B01 / C01)

Status: REVIEW ONLY. All three candidates remain active. No winner is selected. No character sheets, water phases, final masks, or integration manifest are supplied.

## Provenance and material limitations

Three distinct generated 1254×1254 RGB source illustrations are preserved in `sources/`. All use the approved watermill composition as a reference. Each source was independently converted to its target canvas with Pillow BOX resampling. A was explicitly reduced to a 256-color indexed palette (median cut, no dithering); B/C are RGB. These are target-sized raster drafts, not genuinely native-resolution authored pixel art. The stricter native-authorship requirement is therefore **not met**; the original files are generated source-resolution images, not original target-resolution art. No source was reused for more than one candidate. B/C use somewhat different detail and composition, but the mixed-resolution character/environment cohesion cannot yet be evaluated. Small composition differences remain. No characters, smoke, UI or borders are visible in the clean backgrounds on inspection.

## Checks actually performed

PNG IHDR dimensions, color type, bit depth, interlace flag, unique decoded RGB colors and RGB565 counts were checked programmatically. Opacity was checked by PNG color type and absence of a transparency entry. Visual comparison was inspected. The project's `tools/asset_import.py` is not available in this working directory and was not executed. Physical panel testing was not performed. RGB565 previews use channel bit truncation and bit replication to RGB888; they are simulations, not measured display color.

| Candidate | Target | PNG type | RGB colors | RGB565 colors |
|---|---|---|---:|---:|
| A | 240 × 240 | Indexed | 256 | 250 |
| B | 480 × 480 | RGB | 185,760 | 15,870 |
| C | 480 × 480 | RGB | 178,677 | 15,168 |

All PNG backgrounds: opaque, 8-bit, non-interlaced. A renders at exact 2× nearest neighbor, B/C at 1×. Enlarged previews use nearest neighbor.

## Preview guide

- `previews/comparison_480.png`: three equal 480×480 displayed scenes.
- `previews/comparison_RGB565.png`: same comparison with simulated RGB565.
- `previews/*_nearest_960.png`: 960×960 nearest-neighbor enlargements.
- `previews/*_RGB565_480.png`: simulated panel images.
- `previews/*_preliminary_regions.png`: rough overlays (yellow smoke, cyan water bounds, pink walk route).
- `preliminary_regions.json`: coordinate estimates, units, routes, likely occlusion areas and caveats.
- `checks.json`: actual file-level inspection results.

## Review gate

Review A/B/C before character production. Confirm composition, detail readability, clear path width and smoke clearance. A's chimney has approximately 19 logical rows of clearance, just below the suggested 20; adjust during refinement if required. The route/region estimates are not final runtime data. No claim of full technical or artistic acceptance is made. Preserve all three for eventual physical comparison under the original M1-A plan.
