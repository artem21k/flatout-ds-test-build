FlatOut DS V20 - Pickup graphics
Replace only cars.h and skins.h on top of V19. No workflow changes.
Lentus and Crusader: revised nose/tail stations, dedicated 48x32 front and rear UV projections from uploaded original GLBs; level recessed pickup bed with nearly upright sides, original plank/rib art. LOD0 estimate remains 190 body quads per car.
Roamer/Nevada/Canyon: original model material details reprojected onto existing V19 geometry and UV layout, colour-adjusted. Custom opponent skins unchanged. This is an optional visual change. Use the mandatory-only archive to restore all three V19 base textures without losing the Lentus/Crusader fix.
All other CarDef entries, all technical specs, menu statistics, and other texture arrays unchanged. Atlas size and skin count unchanged.
Host tests: v18_models_test (actual cap UV usage), carinterior_test (2496 cases), fo2_specs_test; compiled with UBSan/bounds, all passed. Additional verification of unchanged data and bed geometry. Previews are CPU renders of actual body geometry and atlas; not DS screenshots. ARM9 compilation and DS launch not performed.
