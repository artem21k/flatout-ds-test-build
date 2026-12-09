FlatOut DS V19 - Lentus, Vexter XS and rival cars

Update from V18: replace cars.h, skins.h, carimgs.h, carinterior.h, install.py,
v19_patch.py and .github/workflows/build.yml. Keep v18_patch.py and prior modules.
The full pack also includes the previous replacement headers and patch modules;
it is not a standalone repo or compiled ROM. No DLDI changes.
26 selectable models. Old 25 CarDef entries (including menu values) are unchanged.
Lentus appended at 25, source GLB cross-sections, yellow paint, dark bonnet,
19 stations, 190 LOD0 body quads excluding wheels. Vexter XS unlocked at 24.
Both garage image sizes updated using user-provided screenshots.
Lentus: 4WD, 3 gears, 0-100 target 3.3 s from FO2 screenshot; 224 km/h estimated.
Vexter XS: FWD, 220 km/h, 5.2 s and 5 gears are estimated, FO2 ratings from screenshot.
Lentus uses FO2 ratings for its new menu bars. Existing bars unchanged.
Sally race vehicle now Lentus; correct V18 driver assignments retained. Four models
not present: Fortune (Jack uses Insetta), Shaker (Jason uses Malice), Speedevil
(Jason uses Bullet GT), Ventura (Ray uses Bullet). Their existing fallback paint
and driver behavior retained. Sally uses standard Lentus paint.
Engine atlas remains shared; Lentus uses existing tile 2, full engine redesign not done.

Host tests: all 26 model headers, 52 garage icons, 44 skin references, all physics
rows, 2496 damage/interior cases, 400 arena render-command cases, arena scoring
and spawn checks, V19 patch fixture / previous patch fixtures, Python/YAML/Bash
syntax, preservation of 25 existing car definitions. Straight-line host calibration
3.300 s Lentus, 5.200 s Vexter. No ARM9 compile, DS/emulator test, or real RAM/FPS check.
