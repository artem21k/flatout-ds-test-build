FLATOUT DS V8 — DESERT TOWN
==========================
Replaces Canyon (mapId 3) only. All four V7 car headers are unchanged.

INSTALL (GitHub Actions):
Upload the following nine files, preserving paths (overwrite old copies):
  cars.h, skins.h, carimgs.h, carinterior.h
  desertdata.h, deserttown.h
  install.py, desert_patch.py
  .github/workflows/build.yml
If V7 is already installed, only the last five files are necessary.
The workflow applies the V7 and V8 source patches in its temporary source
copy, so a repository's old main.c is expected. No need to run install.py manually.
Actions -> Build NDS -> Run workflow -> Artifacts -> Flatout-DS.nds.
If stale differing copies exist in source/, remove them before compiling.

For a local source tree only: python install.py PATH_TO_REPOSITORY
This backs up originals to before_v8. --check --staged checks exact anchors.

MAP:
52 control points, 364 equally-spaced road segments; ~1.666 km lap.
Trace is reconstructed from the supplied overhead image, not original meshes.
Start and exact elevation profile are design estimates from the driving video.
Height changes, asphalt/dirt, shoulders, sunset sky, mesas, rock arch, market,
warehouse street, two water towers, sheds, parked vehicles, guardrails,
wooden fences, wire fences, utility poles and wires, chevrons, crates, barrels,
loose tires, painted crossings and a small raised grated industrial section.
The raised section approximates the observed side shortcut on the main route;
there is no separate navigable alternate path. Building facades are simplified.
Breakable objects lose collision and leave flattened displaced debris pieces;
no full rigid-body simulation of props. Solid structures have box collisions.
Map uses existing texture slots; custom asphalt is swapped in/out of the
existing 64x64 road slot; no new VRAM texture allocation. The old Forest and
Harvest route data is unchanged. Scenery LOD and visibility have explicit budgets.

Validation: see validation.txt; host test uses graphics stubs (not real libnds).
No claim of measured Nintendo DS framerate, ARM9 compilation, or exact 1:1 map.
Desert_Town_route.png: trace over source image, not actual game screenshot.
Desert_Town_elevation.png: designed road elevation, not surveyed elevation.
