# LUMEN M1-A — E03 Candidate B: river currents and bridge channel

**Status: owner artistic review. E03-C is exploratory only. No firmware integration.**

## Artistic decisions
The visible stream appears to travel from the mill pool toward the bridge and emerge toward the lower-right foreground. The hidden channel geometry is inferred from the image. Three small current areas (approach, middle, outflow) use directional transport of painted water texture. The bridge tile preserves the arch, abutments, rock and vegetation; its darker existing water remains darker. The optional quiet pool uses slow, low-amplitude horizontal reflection distortion rather than continuous fast flow. No dedicated eddy, waterfall, foam, smoke, wildlife or character assets were added. Existing painted ripples within the selected water interiors may move subtly as part of the general currents. Banks and the water near rock edges are protected by manually traced polygons, conservative chromatic qualification and a one-pixel water-boundary guard. Some water remains stationary by design.

## Source and contract
The unchanged background and the 34 original E01/E02 native PNGs plus their three atlases are bundled under `source/`. Their exact bytes were checked against the prior delivery manifests. Each original frame was compared with the corresponding atlas crop. E01 remains 16 x 150 ms; E02 tailrace 8 x 120 ms and wake 10 x 160 ms as supplied in the accepted source package. This package assumes those delivered E02 clocks remain the approved ones; physical firmware timing was not independently retrieved.

The revised E03 contract and engineering region diagrams/preliminary masks were not supplied in accessible files. The proposed entries use the previously available M1A_ANIMATION_SPEC.md animation_overlay format (opaque RGB PNG, vertically stacked, exact placement, native scale); newer requirements are unverified. The project importer and RP2350 were not run. Timing is separate advisory metadata. There is no added runtime framebuffer or runtime rescaling requirement; actual renderer cost is unmeasured. The supplied masks are authoritative for this review artwork, not certified by engineering.

## Region measurements
Rectangles are [x,y,width,height] in native display pixels, right/bottom exclusive. Moving pixels are the union of RGB565 pixels differing from phase zero in any later phase; permitted pixels are the mask population. Estimated storage is raw 16-bit pixels, excluding headers, alignment or other importer overhead.

| Region | Rect | Area | Permitted | Moving RGB565 | Frames / distinct RGB565 | Phase / loop ms | Raw bytes | E01/E02 overlap |
|---|---|---:|---:|---:|---:|---|---:|---:|
| a_approach | [45, 302, 41, 28] | 1148 | 598 | 583 | 8 / 8 | 200 / 1600 | 18368 | 0 |
| a_middle | [64, 338, 114, 28] | 3192 | 1580 | 1555 | 8 / 8 | 200 / 1600 | 51072 | 0 |
| b_bridge | [291, 380, 100, 55] | 5500 | 2101 | 2009 | 8 / 8 | 300 / 2400 | 88000 | 0 |
| a_outflow | [348, 437, 131, 42] | 5502 | 3220 | 3188 | 8 / 8 | 200 / 1600 | 88032 | 0 |
| c_pool | [83, 368, 88, 22] | 1936 | 1045 | 1016 | 8 / 8 | 600 / 4800 | 30976 | 0 |

Required raw storage: 245,472 B. Optional: 30,976 B. All rectangles are disjoint, including optional and prior tiles. All production PNGs are opaque RGB8, non-interlaced, no palette reduction, and have zero RGB565 transparency-key collisions. Outside permitted masks, every tile pixel equals the original background before and after RGB565 conversion. All 34 previous frame PNGs are byte-identical and prior tiles remain exactly preserved in all combined compositions. Lossless preview decodes and event durations were verified. GIF previews use fixed 256-color palettes, without dithering; stationary pixels do not vary across each decoded GIF. APNG previews retain full RGB. This does not establish hardware stability or artistic acceptance.

## Review and reproduction
- `required/`: three E03-A current atlases and one E03-B bridge atlas, individual frames and two-layer OpenRaster sources. `exploratory/`: E03-C only, with independent manifest entry and mask. Excluding it requires no modification to required files.
- `annotations/`: local/global permitted masks, RGB565 moving-footprint masks, labelled region images.
- `previews/`: native and 4x GIF/APNG loops, full 480x480 composites, enlarged lossless 960x960 composite, pool static/animated and full-scene off/on comparisons (left off, right on). Phase sheets show original patch first, followed by frames 0–7. All previews use actual source frames. Full off/on GIF samples the underlying independent clocks every 100 ms for a synchronized visual comparison; exact event timing is in the individual APNGs.
- `build_e03.py`: reproducible animation builder with bundled references (Python 3, Pillow, NumPy, SciPy). Frame sheets and group mask convenience files were added after the build. `checks.json`: detailed validation measurements and locked file digests. `SHA256SUMS.txt`: shipped-file hashes.

The production phases are localized source-texture advection with wrapped sampling ramps and restrained edge feathering, not independently painted new water patterns. Crossfades can soften some fine water detail. The river's exact flow direction, shadow edges and mask semantics are artistic interpretations. No claim is made that playback has been independently judged in real time or physically verified. The mathematical repeat endpoint matches phase zero; visual continuity at the wrap still requires owner judgment. The preview common period is 4.8 s, but clocks are independently evaluated and need not be coupled in firmware. Stop for artistic review; do not integrate exploratory C unless expressly approved. Candidates A and C remain untouched; no final candidate selection.
