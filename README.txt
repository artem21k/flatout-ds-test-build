FlatOut DS V10 — stats and track menu (incremental update for V9)

Upload these six files to the ROOT of the existing V9 repo, keeping the workflow path:
  cars.h
  track_menu_art.h
  install.py
  menu_patch.py
  desert_patch.py
  .github/workflows/build.yml
Do not replace the remaining V9 headers, music or the original main.c manually.
GitHub Actions applies the patches in a temporary staging folder and compiles main.c only.

20 of the 21 existing models have updated ratings based on the supplied reference.
Venom keeps its previous provisional ratings. CTR and Crusader ratings are in car_stats.csv
but those models are not added. Shaker is skipped. Vexter XS remains reserved as in V9.
Splitter is now FWD as shown in the reference. Sunray's AWD label is respected by the drivetrain.
Race speed caps are approximate gameplay values: 27 + 4.3 * rating (world units/s),
with existing separate caps for Truck (38), Flatmobile (100) and Venom (36).
Nominal displayed km/h = cap * 5; actual speed depends on physics and AI modifiers.
Engine acceleration coefficient multiplied by 0.90, not the displayed rating.

Race menu: Forest -> Harvest -> Desert Town. A opens details, A again selects the track.
Y opens/closes the same four existing settings (bots, AI, laps, test drive).
B returns to previous page. Touch thumbnails select tracks; touch same track/details panel confirms.
Best lap records are per track, in RAM for the current session (not written to SD).
The first start-line crossing starts the timer. A complete lap must pass all 3 sectors.
Manual/automatic reset and reverse crossing invalidate the attempt.

Validation: all 15 new text anchors found once in GitHub main.c; isolated C host tests
for menu layout, car header and lap timer passed with UBSan; YAML/Bash/Python syntax checked.
Geometry, texture/skin IDs, maps and V9 systems are retained. No full devkitARM build or DS test.
