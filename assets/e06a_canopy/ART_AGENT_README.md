# LUMEN E06-A canopy refinement — artistic review

Authoritative handoff commit 11209e9f8fdf1fafa103f82c5861c2e68cb9b7d5. Exact specified rectangles; A1 replaces baseline, not simultaneous. All 123 historical PNG frames verified and preserved, plus 12 live atlases copied byte-identically from handoff. Historical keyed smoke and live opaque smoke are distinct representations.

Artwork: manually bounded foliage envelopes and source-pixel, tapered nearest-neighbor displacement, with revealed backing drawn from adjacent source sky. No runtime deformation or regenerated background. Masks are not direct survey mask copies; color-assisted protection is approximate. Each phase has editable rest/backing/foliage ORA layers. Possible minor edge discontinuities and stepped native movement; not individually hand-painted. Silhouette tables are an approximate leaf-classification proxy.

Timing: 16 logical phases x 200ms plus 2800ms final-frame resting hold = 6000ms. Phase offsets added before modulo: A3 1000, A1 500, A2 0. Same artwork and timing reused. Baseline timing unchanged. Review samples 12 seconds at 150ms, enlarged environmental GIFs 300ms; GIFs approximate color, APNG exact RGB. Samples do not represent exact hardware scanout or whole-scene repetition.

Integration: full alternative manifests are based on the supplied live manifest and remove baseline canopy in A/B/C. Assets root contains original file paths. No importer, host, sanitizer, firmware or physical checks executed. Local checks, exact resting frames, zero masked/protected changes, per-row silhouette proxy, RGB565 dedup estimates and overlap checks in checks.json. No physical visibility or artistic acceptance implied.

Source scripts included; to reproduce use original paths in scripts or edit them to point to the included reference_handoff and original E05 archive. All authoritative native PNGs and editable sources provided.
