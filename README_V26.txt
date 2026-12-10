FlatOut DS V26 — Water Canal city passages (V25 base)

Install update files at their existing paths, including .github/workflows/build.yml.
Full ZIP is cumulative update files, not a complete original repo or NDS ROM.

Reference: supplied Selo's Car Pack 2026-12-09 19-37-11.mp4, 155.89 seconds;
52 frames sampled every 3 seconds. The city shops and gated tunnel are visible
in the final third. Added a DS-specific approximation using the existing route.
- Eight accessible shop shells on the city straight before the final corner.
- Sixteen independent glass panes and sixteen breakable interior crates.
- Glass is opaque tinted for cost reasons; it vanishes when hit and does not
  create full rigid-body debris. Rear/side walls remain solid.
- Widened the floor near final bridge to give a parallel side passage and
  added a divider. It reconnects to the existing canal. Main route unchanged.
- Shared ground/traction and off-track detection for shop interiors and branch.
- Reuse existing textures and world-space batches; no new VRAM slots or matrices.

Host tests: 392 stations, 2744 cross-section coordinates, 145 existing props,
8 shops and 11 side-passage stations; ASan/UBSan; patch fixtures; YAML/Python.
Max conservative host mock: 268 map quads, 3 matrix pushes, 11 batches (V25: 260/3/11).
This is an approximation, not exact original shop or tunnel coordinates.
No ARM9 compilation, physical DS test, verified FPS or total linker RAM measurement.
