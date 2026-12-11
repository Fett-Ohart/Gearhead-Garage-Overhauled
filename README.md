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

## Rebuilding the asset pack
One command rebuilds everything in `assets/out/` from the clean game copy and `reference/updates/`
(about 1 minute; needs Python 3 with pefile, unicorn and Pillow):

    python3 -I tools/build_assets.py [--zip /mnt/project-files/gearhead.zip] [--out assets/out]

It writes `MANIFEST.txt` (sha256 of every output file). Note: files written into the project-files
storage get a C2PA provenance block added to JPG/PNG/WAV files afterwards, so their bytes (not their
pictures or sound) differ from a build on local disk.
