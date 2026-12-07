FLATOUT DS V9 — DESERT TOWN / AIR NITRO UPDATE

INSTALLATION (from V8): upload these five files, replacing the existing versions:
  desertdata.h
  deserttown.h
  desert_patch.py
  install.py
  .github/workflows/build.yml
Then run Build NDS in GitHub Actions. The four V7 car headers are included unchanged
for a full installation if necessary. The workflow stages the sources and applies the
patch automatically; do not manually apply the patch to the GitHub main.c unless needed.

Changes:
- Descending start, banked left turn, lower canyon and subsequent climb. Continuous
  multi-band cliff ribbons on both sides of the canyon; wide shoulders follow elevation.
- Two main junctions: separate right dirt road; separate left warehouse road and raised
  left warehouse route, with the main road on the right. All paths share lap progress.
- Optional ramps: town entrance with truck, elevated warehouse route, final ramp.
- Higher shops and warehouses; fewer buildings immediately at town entrance.
- Gas station canopy and pumps, three breakable billboards, fences, cardboard boxes
  (only 1% velocity reduction), five parked cars (push up to 2.5 m, 14% velocity reduction).
- Airborne nitro applies to all tracks: 60 physics ticks before reward, 30 points per
  simulated second thereafter; landing resets the delay, maximum 100. Constants
  AIR_NITRO_DELAY and AIR_NITRO_PER_SEC in desert_patch.py are tunable.
- No new VRAM texture slot. V7 car bodies, paint and interior system unchanged.

TESTING: see validation.txt. Host tests use renderer API stubs and geometry/collision
checks; the screenshots use the actual emitted V9 vertices with approximate PC textures.
ARM9 compilation, emulator gameplay, air-time in an actual race and real DS FPS have
not been verified. Heights, placement and branch shapes are approximate from the
recorded video and overhead map, not exact original world coordinates. AI remains on
main racing line (player can choose alternatives). Parked car motion is deliberately
limited. Gas station collision is a simplified bounding box. Map culling may still
cause distant scenery to appear/disappear; nearby cliff faces share endpoints.
