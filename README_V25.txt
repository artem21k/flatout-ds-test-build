FlatOut DS V25 — native low-poly map rendering (V24 base)

Install all files from the update ZIP at the matching paths in the GitHub
repository, including .github/workflows/build.yml. The full ZIP contains
cumulative update files, not a standalone ROM or full original repository.
Use the original main.c: install.py patches a staging copy during the build.

Derby arenas:
- Cache the floor as merged, same-material flat rectangles at map load.
  144 original cells per arena are covered exactly once. The uneven Derby
  Bowls retain their physical height samples and triangle splits.
- Gas Station and Skyscraper now have flat driving surfaces (removed sampled
  noise up to 0.5 m); Parking Lot was already flat. Skip four redundant
  slope queries per vehicle on these three arenas.
- Keep complete building shells and reject only faces conservatively outside
  the camera frustum. Nearby collision props have 3 faces; distant props
  have a single visual proxy. Structural roof posts keep their full models.
- Extend 12 Skyscraper columns to the upper deck; rebuild the 32 internal
  wall collision segments from the 8 in-bounds rendered columns. The other
  columns are outside the arena boundary. Static columns remain unbreakable;
  existing breakable props and roof behavior are unchanged.
- Stop updating debris motion when its speed is negligible.

Water Canal:
- One continuous backing plane rather than nine matrix-transformed tiles.
- Submit solid building/bridge and prop boxes in six texture batches with
  one world matrix. Render the two facing sides and roof, plus underside
  for elevated thin bridge slabs. No arbitrary whole-building budget cut.
- The route, 392 physics stations, 145 breakable props, and V23 source
  textures are preserved. This is still a simplified map, not a direct BSP port.

Same host fixtures, V24 -> V25 maxima (map only, excludes cars/sky):
Derby: 570 -> 441 quads, 8 -> 8 matrix pushes, 11 -> 11 begin batches.
Water Canal: 330 -> 260 quads, 50 -> 3 matrix pushes, 28 -> 11 begin batches.
The actual frame rate cannot be deduced from these counts.

Checks: 9 host C tests and 8 Python patch fixtures; ASan and UBSan for the
Derby and Water Canal modules. 864 original terrain cells covered exactly
once; 32 construction collision segments match rendered faces; 48 spawns,
709 Derby prop break cases, 145 Water Canal prop break cases, 3296 combined
map render scenarios; original 26 cars remain unchanged.

Memory: V21.1 lossless asset packing retained. New floor cache uses about
2 KiB of static RAM; city batching uses small temporary visibility arrays.
The ARM9 linker still enforces its original memory limit. No devkitARM or
physical Nintendo DS is available here, so ARM9 compile, exact linker RAM
headroom, actual FPS and the displayed graphics are not verified.
