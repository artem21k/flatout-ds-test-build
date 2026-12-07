FlatOut DS V5 — Road King complete body and paint redesign

Upload these five files to the existing repository, keeping their paths:
  cars.h
  skins.h
  carimgs.h
  install.py
  .github/workflows/build.yml

Keep the existing main.c, audio.h, drivers.h and all other files. Do not run the old V3 installer. The new workflow applies install.py to temporary build sources automatically. The older workflow alone does not apply these repairs. If you have both root and source/ copies, remove outdated duplicates.

Rollback: original CarDef and garage images for Roamer, Nevada, Canyon and Truck; original paint arrays for the three pickups and original Truck atlas via textures.h. Other models and paints remain unchanged from V4. Road King: new reference-fitted 17-station body, full front fascia, twin grille, paired headlights and rear lights, integrated tail lip, mirrors, exhaust outlets, two newly mapped DS-style liveries, garage icons. The old V4 corrections remain included.

Fix: 21 explicit speed/hit/audio entries, nonoverlapping skin IDs, safe garage wrap and indicator positioning, V3 rival car assignments, 8 VRAM car texture slots. No physics redesign or acceleration tuning. Vexter XS stays reserved. The new maximum speed values are the same provisional values as in the V3 installer.

Checks: all 20 expected source patterns matched GitHub main.c, drivers.h and audio.h as inspected; C host test of all headers; repeated patch on representative fixture; YAML, Bash and embedded Python syntax validated. Full devkitARM build and physical DS test not performed.

Road King preview is a software rendering of the exported geometry, not a Nintendo DS screenshot. Wheel appearance in-game uses the original wheel renderer.
