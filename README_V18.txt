FlatOut DS V18 — New Cars & Bonus Physics

UPDATE FROM V17: upload the following files to the same paths in your GitHub repo:
  cars.h, skins.h, carimgs.h, carinterior.h, install.py, v18_patch.py,
  .github/workflows/build.yml
Keep existing main.c, drivers.h, audio.h, textures.h, maps.h and earlier map files.
The workflow patches these base sources in a temporary staging directory. No DLDI changes.
The FULL archive includes the earlier V15–V17 replacement headers and patch modules too;
it is an update pack, not a standalone source repository or a compiled NDS ROM.

25 CarDef entries, 24 selectable, Vexter XS still reserved (index 24).
0..19 unchanged indices. New slots 20 CTR, 21 Switchblade, 22 Crusader, 23 Scorpion.
CTR copies CTR Sport geometry exactly. Separate orange/dark paint, stats and icons.
Flatmobile rebuilt from supplied GLB with separate simplified windshields and tail fins.
Switchblade, Crusader and Scorpion use source-derived cross sections, original texture
projections reduced to the DS 128x64 atlas, and user-requested paint adjustments.
Four source GLBs were inspected; 3D models are low-poly approximations, not exact
original meshes. Wheels/mesh details simplified. New damaged bays reuse compatible
existing engine tiles; authentic engine redesign is not part of this update.
All 126 old menu bars preserved. Truck: old acceleration coefficient, 190 km/h
legacy cap, FO2 technical ratings, screenshot icons. Flatmobile: FO2 549 km/h nominal
cap, estimated 1.0 s 0–100 target, special arcade longitudinal grip (not lateral grip).
CTR 181 km/h / 5.93 s; Scorpion 219 km/h / 5.45 s; Switchblade 199 km/h /
estimated 5.35 s; Crusader estimated 201 km/h / 5.55 s. Missing measurements and gear
counts are estimates or retained defaults. See fo2_stats.csv for calibration results.
Driver mapping: Sofia CTR (race), Katie Switchblade (derby), Frank Crusader (street),
Ray Scorpion (street); driver personality stats retained. 8 VRAM paint slots unchanged.

Tests: header geometry/index/UV/skin/icon/stat checks with UBSan; 2400 interior
scenarios; 400 arena render cases; 54 arena scoring cases; 35 spawn checks per arena;
all staged patch fixture tests; source pattern and YAML/Bash syntax checks. Straight-line
host equations are calibration tests, not real gameplay or ARM9 compilation.
No full devkitARM toolchain or DS emulator in this environment; actual compilation,
RAM headroom and hardware FPS remain unverified. No remote repo files changed.
