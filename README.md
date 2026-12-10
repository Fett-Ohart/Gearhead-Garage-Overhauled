# Gearhead Garage personal rebuild (Plan 2)

Private, personal-use rebuild of Gearhead Garage as a native Linux game. Never shared or uploaded.
Plan: https://claude.ai/artifact/DERavTK4PtVTqPUYqNPiSx

## Layout
- `reference/` – original inputs: official update files (the full patched game is /mnt/project-files/gearhead.zip, kept untouched)
- `tools/` – unpackers and converters
- `assets/` – converted asset pack (`assets/out/` is generated, not stored)
- `src/` – engine and hook DLL source (later phases)
- `docs/PARTS.md` – log of every part, one checkpoint each

## Checkpoints
Every part ends with a Git commit tagged `part-<phase>.<n>`. To go back to any part: `git checkout part-0.1`.
