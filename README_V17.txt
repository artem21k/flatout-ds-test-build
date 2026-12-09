FlatOut DS V17 — FO2 Technical Stats & Garage Art
Mainline V16; DLDI, cars' geometry, maps, modes, audio and engines unchanged.

Update from V16: upload cars.h, skins.h, carimgs.h, install.py, menu_patch.py
and .github/workflows/build.yml, preserving their paths. Run GitHub Actions.
The tests/, future_cars/, CSV and preview PNG files are reference/test data only.
Keep the original repository's main.c, audio.h, drivers.h, textures.h and other
base sources; the installer patches the staged sources during compilation.

18 present cars updated using only the FO2 columns in the supplied screenshots.
The six numerical garage bars remain exactly V16 values. The drive labels and
actual drive types are corrected for Canyon, Sunray, Chili Pepper, Insetta Sport.
Real top speeds and zero-to-100 times supplied in the screenshots are used as
calibration targets. Missing values are estimates; see fo2_stats.csv for each
source and calculated result. Missing gear counts retain five gears. Ratios
within each gear are approximated. AI difficulty/personality, damage, surface
and nitro still modify performance; a fixed straight-line test is not an actual
DS race. The AI 95% player-speed floor no longer overrides referenced models.

Both 128x53 and 64x27 garage icon arrays use the supplied FO2 car screenshots
for the 18 matching models. The three models without screenshots keep their
existing icons and stats: Truck, Flatmobile, Vexter XS (hidden in garage).
Only regular Bullet base paint atlas is recoloured (blue instead of red).
Bullet GT's texture and all other 38 skin arrays are unchanged. This is a colour
adaptation of the existing atlas, not a new original UV texture.
CTR and Crusader are not in the current CarDef list; their cropped icons and
reference stats are retained separately for future use. No new car slots are
created. No cars removed. No FOUC values used.

Validation: compiled header/array host test with UBSan, staged patch anchor
fixture and rejection/idempotence tests, 18 straight-line equation simulations,
previous arena, destruction/rendering and interior tests, YAML and shell syntax.
No devkitARM toolchain or DS emulator available in this environment; full ARM9
build and actual gameplay are NOT verified. No remote GitHub files changed.
