# LUMEN — M1-A E04 Candidate B chimney smoke

**Artistic review only.** Continuous and intermittent options are both awaiting owner selection. No firmware changes or other animation work. All 74 archived E01–E03 water PNGs and all eight source atlases are copied unchanged from the prior approved packages, including the E03 pool asset. The original background is unchanged. The installed firmware was not read; water timing is inherited from the archived art packages, as requested.

## Artwork and timing

The chimney is capped; the plume is interpreted as exiting the right-hand vent at approximately (326,60), rising around the cap before expanding and drifting to the right. The geometry is protected by a hand-defined permitted region and the final union mask. Smoke is constructed as two variations of a 24-phase native-resolution plume, with irregular expanding lobes, cool body shading and warm sunlit wisps. This is procedural native-pixel artwork, not independently generated images or hand-painted full frames. It remains subject to artistic review.

- Both behaviors derive from the same two plume variants. 200 ms per phase, 4.8 seconds per plume.
- Continuous: emissions every 800 ms, alternating variants, eight-phase repeating composite (1.6 seconds).
- Intermittent: alternating emission variants at 0 and 6.8 seconds of a 14.4-second illustrative repeating schedule. Gaps of 6.8 and 7.6 seconds include 2.0 and 2.8 seconds without smoke. This is deterministic variation, not randomized production behavior.
- Proposed local rectangle [318,15,42,49] in physical coordinates. Actual union of changed pixels: 536; zero overlap with water rectangles. `annotations/` contains the exact mask and a placement diagram.

## Asset representations and contract blocker

The E04-specific contract and annotated chimney preparation diagrams could not be located. Available older M1A documents specify a transparent, hard-alpha animation overlay, not an opaque water tile. The contract-specific representation, allowed frame counts, palette rules, scheduler and clearing semantics need confirmation before integration.

- `alpha_master/`: two 42×1176 RGBA8 atlases and 48 individual editable alpha-master phases. Requires real alpha blending for dynamic smoke compositing. The existing older renderer explicitly does not support partial alpha. Do not feed these masters into that importer.
- `assets/candidate_b/e04_smoke_phase_bank.png`: 42×2793 binary-alpha atlas of 57 distinct phases, including one empty frame. A background-matched alternative: alpha blending is performed offline against the exact original sky pixels, and only changed pixels are included in the keyed tile. This reproduces the intended appearance at the original placement without runtime alpha blending, provided the renderer restores the original background in the dirty region before drawing each phase. It is not suitable for moving the plume to a different background or applying it over other changing layers without recomputing the colors.
- `assets/candidate_b/e04_smoke_continuous.png`: eight-phase 42×392 keyed atlas using the established vertical overlay layout; provided as a convenience for the simpler continuous mode. Do not load it in addition to the shared phase bank. The manifest proposal uses the older schema; the shared bank uses explicit index sequences in `timing_and_placement.json`, whose scheduler support is unverified.
- No palette quantization applied to production PNGs. Keyed bank has 1178 opaque RGB888 colors, 53 opaque RGB565 colors (54 including key). If a 32-color limit applies to smoke, a palette exception or separately approved artwork refinement is needed. Raw RGB565 estimates: 234612 bytes for the bank; 32928 bytes for continuous-only. Actual packed storage is unknown.
- Editable OpenRaster phases reconstruct the alpha artwork exactly. Python scripts reproduce the phase assets and review previews from the included original sources. `prepare_sources.py` documents original archive acquisition; no need to rerun it to rebuild from included source files.

## Preview and validation

All GIF/APNG previews use the actual keyed frame bank and the original background. The environment previews include the eight approved water assets sampled at 100 ms intervals using their own archived timing. This is a review sampling cadence, not an exact presentation of every water phase duration. GIFs use a common reduced display palette; lossless APNGs preserve RGB colors. The intermittent loop is longer to show the quiet intervals. The native chimney preview is an 84×72 contextual crop at 1:1. Enlarged views use nearest-neighbor scaling.

`validate_delivery.py` checks the original 74 frame hashes, 57 keyed atlas phases, PNG format, binary alpha, key collisions, mask containment, 48 editable-layer reconstructions, and 192 matched-time full-scene comparisons against the smoke-off preview outside the smoke mask. Decoded full-color previews matched their source compositions. Artistic real-time playback and project importer/hardware validation remain pending. No firmware integration performed.

Reproduce: `python build_e04.py && python validate_delivery.py` with Python 3, Pillow and NumPy.
