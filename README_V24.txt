FlatOut DS V24 — map geometry and performance recovery (V23 base)

Install: upload every file in the update ZIP at the same paths, including
.github/workflows/build.yml. The full ZIP contains cumulative patch files,
not the upstream repository or a compiled ROM. Do not overwrite main.c with
an already-patched staging copy. Build NDS via GitHub Actions.

Derby:
- Cache the ground height of each intact prop at arena creation. Collision
  queries now use a shared 8x8 spatial index (bitsets), with full-scan fallback
  for larger car radii. No per-prop terrain height queries during collision.
- Coarsen the height grid from 24x24 to 12x12; renderer and physics use the
  same height samples. Cache cell bounds and reciprocal sizes; broad-phase
  integer checks precede expensive wall collision math.
- Replace truncated BSP triangle fragments with complete low-poly warehouse,
  market and construction shells. Preserve original stadium perimeter in
  paired quads. Skyscraper has complete floor slabs, columns and collision
  walls around added in-arena supports. Building positions/footprints derive
  from original BSP data; simplified volumes and support heights are approximate.
- Four chamfered grass islands in Parking Lot are based on actual BSP bounds.
  Small curbs are decorative geometry; the main parking surface is flat.
- Draw nearby props as cheap 3-face models and distant props as single
  camera-facing proxies in one batch. Structural supports are drawn together
  with visible roofs, not arbitrarily cut by a polygon budget. All 709
  breakable props, 10 collapsing roofs and 6 fuel pump effects retained.
- Adaptive low-detail opponents on Derby (near opponents may remain at LOD1
  when performance permits). Keep the original physics, scores and game modes.

Water Canal:
- Reviewed 26 video samples across the supplied 156-second recording.
  Retain V23 centerline and correct direction; use a smoothed BSP elevation
  profile, continuous channel banks, flatter channel bottom, and narrower
  asphalt/sidewalk city cross-sections. Recompute 135 render spans, retain
  392 physical stations. New profile passes 2352 projected polygon checks.
- Extend building walls down to backing terrain; add three simplified covered
  sections based on actual BSP TUNNEL_ROOF footprints, with approximate
  clearances and supports. City geometry still simplified, not a direct port.
- Reuse TX_ROCK for original warehouse texture; restore all six texture slots
  on map switch. No new texture VRAM slots. Batch road by material using one
  shared world matrix; cache segment reciprocals and replace four extra
  height samples per car with a local slope calculation.
- Keep 145 breakable props, original route length and track/menu name.

Host tests: all 9 C tests and 8 Python patch fixtures passed; both map modules
passed AddressSanitizer and UBSan. Derby: 48 spawns, 1014 height samples,
709 break cases and 709 indexed/full-scan collision equivalence cases,
1728 render scenarios. Water Canal: 392 stations, 2744 profile points, 145
break cases, 1568 render scenarios and texture restore. Comparative stub
maxima (excludes cars/sky): Derby 888 -> 570 quads, matrix pushes 39 -> 8;
Water Canal 298 -> 330 quads (extra structures), begin batches 81 -> 28,
matrix pushes 58 -> 50. These are host command counts, not DS FPS or timings.

V21.1 lossless car resource packing remains unchanged. Static mesh data is
smaller; added spatial index and caches use a few KiB. Actual ARM9 compilation,
linker memory use, video output and physical DS FPS remain unverified; devkitARM
is unavailable in this environment. 20–25 FPS is a target, not a measurement.
