FLATOUT DS — V7 SUNRAY & CHILI PEPPER

V7 changes: Sunray hand-fitted to supplied original GLB, new blue/orange #81 and yellow/black #70 atlases, new garage icons. Chili Pepper: removed 3 detached black wing boxes; kept red roof wing in body. All other models, paints and V6 engine/interior code unchanged.

FLATOUT DS — V6 ENGINE & INTERIOR PACK

INSTALLATION
Upload these six files into the repository, replacing previous copies:
  cars.h
  skins.h
  carimgs.h
  carinterior.h (new)
  install.py
  .github/workflows/build.yml (replace the existing workflow)
Run Actions -> Build NDS. The workflow stages the sources and applies install.py.
The older main.c, drivers.h and audio.h in the repository are accepted by the installer.
Do not use the old build.yml, as it will not activate the new rendering code.
Preview PNGs and validation.txt are informational and need not be uploaded.

V6 CHANGES
- 21 distinct stylized engine bay images, one per CarDef ID; three interior material tiles.
- One 64x64 16-colour atlas, replacing the existing 32x32 direct-colour engine texture.
  The pixel data occupies the same 2048 bytes of texture VRAM A/B. One 32-byte
  palette uses bank E. No additional per-car texture slots or dynamic uploads.
- Engine/boot/door inserts follow the same deformed model stations and LOD as the
  removed outer panels. Opaque backing, floors and bulkheads block see-through gaps.
- No interior geometry is drawn for undamaged cars. Distant LOD omits redundant floors.
- Corrected 9 previously tiny hood-detachment ranges; the outer mesh and paint
  of all cars are unchanged from V5. The V5 Road King and restored pickups/truck remain.
- V5 compatibility fixes for garage, skins, driver cars, audio and speeds remain.
- Images are intentionally simplified 16x10 pixel illustrations, not exact OEM engines.

VALIDATION
Host C test exercised all 21 cars, 3 LODs, 16 damage combinations and both camera
modes (2016 cases). Tested tile mapping, UV bounds, vertex ranges, no undamaged
interior polygons, and all hood-damage combinations. Installer repeated successfully
on a source-anchor fixture. Relevant V6 anchors confirmed in the current GitHub main.c.
YAML, embedded Python and Bash syntax checked. Full devkitARM/libnds compilation,
VRAM allocation and visual behavior on the actual Nintendo DS are not yet tested.
See validation.txt for per-car counts; these are interior quads before accounting
for the outer body quads that disappear when parts detach.
