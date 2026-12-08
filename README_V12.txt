FlatOut DS V12 — Desert Town fix / Gas Station

Copy all files in this archive to the same paths in the root of the existing GitHub repository. Overwrite previous versions. Run the existing GitHub Actions build using the supplied updated workflow. Do not copy host C test files into the game source directory.

Desert Town: corrected neutral surfaces instead of hazard-stripe wall texture, non-overlapping wall window/door geometry, varied pitched/flat roofs, narrower wood ramps, truck deck, moved station later on the right, steel perimeter barriers, closed sky, more continuous dirt canyon. The breakable shortcut gate remains intentionally destructible. All cars, stats, V10 menu, nitro and prior damage changes are retained.
Gas Station: standalone free-drive option, without derby victory/contact timer or bots. Old Stadium/Junkyard remain inaccessible; no new derby map added. Original FODS icon is included and embedded in the build fallback.

Validation: host C/UBSan map tests and Python/YAML/shell syntax, plus source anchor comparison against GitHub. ARM9 compilation and actual DS visuals not tested. Placement based on annotated minimap images, not exact original coordinates.
