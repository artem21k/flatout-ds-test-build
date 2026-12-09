FlatOut DS V21.1 — RAM/linker hotfix for V21 (Water Canal 1)

Replace these two files in the GitHub repository:
  memory_pack.py (repository root)
  .github/workflows/build.yml (replace existing workflow)
Keep all other V21 files as-is, including the original carimgs.h and skins.h.
Run Build NDS again. The workflow compresses assets only in the temporary source tree, after V21 source validation.

96 RGB5551 assets (44 skin atlases + 52 garage images) packed losslessly: 1,163,520 -> 504,924 payload bytes. Estimated saving after ARM descriptor/alignment overhead and 16 KiB shared scratch buffer: >=640,676 bytes before decoder code. Original images, maps, physics, sound and game modes unchanged. Unpacking occurs only at icon draw or skin upload; data cache flushed before DMA upload.

Local tests: 96 exact C comparisons against the original data (all 581,760 pixels), 192 capacity/truncated-stream checks, 2 malformed token checks, 11 synthetic roundtrips. GCC host AddressSanitizer and UndefinedBehaviorSanitizer passed. Python syntax, YAML and shell syntax passed. Exact integration anchors checked against V21 fixture and original source excerpts, not full final ARM9 tree. devkitARM and DS runtime not available locally; actual linker success, heap headroom and FPS need confirmation in GitHub Actions/on hardware.
