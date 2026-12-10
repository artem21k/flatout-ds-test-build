FlatOut DS V27 — map geometry and build verification
Base: user-supplied flatout-ds-test-build-tung.zip (8e28786c51b15bfd81ca9e78aeefcdfe05a16040).
Install: replace root files from the update ZIP, including .github/workflows/build.yml.
The root build.yml is a mirror; GitHub Actions uses .github/workflows/build.yml.
Run Build NDS on branch tung. Download the newly named Flatout-DS-V27 artifact.
The main menu reads V27 R<run number>; Water Canal and Derby HUD shows approximate FPS.

Water Canal: original 392 checkpoint centerline retained; native cross-section adapted for two side
corridors at the first and last turn (BSP gate coordinates used as reference), separate breakable gates,
tunnel roofs/outer walls, a simplified stadium shell, taller storefronts with pilasters and canopy,
existing destructible shop interiors, and minimap branch marks. Not an exact reproduction of every BSP face.
Derby: fences on all six arenas, shared collision boundary; driveable inclined perimeter on Bowl 1–3
and Skyscraper (not vertical wall physics). Skyscraper slabs re-authored within arena, 12 matched
columns/48 wall segments; background shells kept outside playable bounds. Conservative distance culling.
Vehicle, music, other races and existing arena modes retained. Memory packing retained.

Local verification:
- Ran actual workflow source-preparation script, including exact-pattern checks and lossless packing.
- All shell steps passed bash -n; YAML parsed.
- gcc -std=c11 -O1 -g -fsanitize=address,undefined -I. tests/v27_maps_host.c -lm -o /tmp/v27_maps_host
  /tmp/v27_maps_host
  PASS 3187 checks. Max vertices in mocked renderer (excluding roof helpers, cars/sky): Derby 2628; WC 1200.
- No complete ARM9 compilation or actual DS execution: devkitARM/libnds not installed in the test environment.
- FPS target 20–25 and final EWRAM consumption remain unverified. The counter is diagnostic, not a performance promise.
