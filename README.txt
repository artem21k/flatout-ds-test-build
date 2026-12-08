FlatOut DS V11 — Gas Station Derby (incremental update for V10)

Upload all files in the archive to the existing V10 repo root, preserving .github/workflows/build.yml.
The previews/ directory and README are optional, not compiled. The original icon.bmp is included.
Run Build NDS. The workflow stages only main.c and .h files, and applies V10 then V11.

Gas Station Derby replaces both old arena selections. Index 1 is reserved internally so race map IDs remain unchanged. No changes to V10 cars or race maps.
Arena is a simplified reconstruction from the supplied screenshots and 65-second video, not a direct model extraction. Three striped shelters, four industrial awnings, perimeter buildings, road, forecourt, 108 breakable props, cosmetic animated explosion sprite and smoke. Props leave simplified displaced pieces. Canopies fall when their supports are broken; perimeter buildings remain fixed. Other five derby cover images are preserved for future maps in previews, not selectable yet.

16x16 explosion sprite costs 512 bytes of direct-color texture memory; if allocation fails, use existing smoke texture. Render budgets cap arena geometry to at most 540 polygons before particles and cars at performance level 0, 408 at level 3. Visible props are prioritized by distance. This is not a measured DS FPS result.

Host C/UBSan: 108/108 prop collision cases, shelter collapse and reset, sprite lifecycle, render budgets over 324 camera/LOD combinations, spawn clearances for 2–8 cars. YAML/Bash/Python syntax checked. Current GitHub anchors checked; full ARM9 build and DS gameplay not tested.
