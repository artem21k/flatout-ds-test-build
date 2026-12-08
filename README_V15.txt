FlatOut DS V15 — Graphics Fix (mainline V14)
Install over V14: replace gasstation_render.h, parkinglot_render.h, deserttown.h, install.py, .github/workflows/build.yml; add depth_patch.py and roof_metal.h. All seven are required. Complete replacement asset/patch pack included; keep the original repository source files, music, etc. No ROM included. No DLDI changes. Do not upload the tests into the source folder.

Changes:
- All five maps: W depth buffer in perspective rendering; visual backing ground lowered where applicable (collision heights unchanged).
- Forest / Harvest: remove deliberate coplanar overlaps in rock/grass subdivision; shared fixed point coordinates; lower verge render surface, partition barn window frame/glass and avoid a window intersecting the door. Fine T-junction cracks still need hardware testing.
- Desert Town: separate branch surfaces, wood seams and road bands by height, increase separation on canopy trim and pump panel. Original layout and physics unchanged.
- Gas Station: concrete and road/marking surfaces at different heights; replace inappropriate TX_WALL hazard-stripe material with concrete; gabled corrugated rusty roofs on industrial buildings/awnings, red-and-cream fascia exclusively on fuel canopies. Two optional 16x16 RGB555 textures use 1024 bytes of VRAM; fallback uses solid white texture with vertex colors. Roof collapse logic unchanged.
- Parking Lot: concrete tile material and exact tile boundaries, separated grass/curb/paint planes, more separation between signs and windows, underside of awnings. No changes to scoring, collision objects, drivers, cars, music or the FODS icon.

Preview images are software projections captured from the C arena geometry and simplified texture sampling. Not hardware screenshots; culling, effects, sky, cars, DS color precision and texture sampling can differ. Minor tile boundary rounding was fixed after initial capture; camera views still reflect the same layout.

Validation: host C/UBSan collision and renderer command tests (400 render cases + two texture allocation failure cases), Python patch fixture tests and YAML/Bash syntax. Source anchor checks against GitHub main.c/maps.h. No full ARM9 compilation or real DS visual test here. Cannot guarantee elimination of all z-fighting. Use the provided workflow to build the ROM and validate it on hardware.
