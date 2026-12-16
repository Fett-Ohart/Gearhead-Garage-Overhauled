# Gearhead Garage: Overhauled (personal rebuild, Plan 2)

Gearhead Garage: Overhauled is a private, personal-use rebuild of Gearhead Garage as a native Linux game. Never shared or uploaded.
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

## Building the game (phase 1 onward)
C++20 + SDL3 (downloaded and built in, linked statically). Needs cmake, ninja and a C++ compiler; the
Windows build needs mingw-w64.

    sh tools/build.sh linux       # /tmp/gearhead-build-linux/gearhead, runs the tests
    sh tools/build.sh windows     # /tmp/gearhead-build-windows/gearhead.exe (64-bit, no extra DLLs)
    sh tools/build.sh sanitize    # AddressSanitizer + UBSan build; run with LSAN_OPTIONS=suppressions=tools/lsan.supp

Run: `gearhead` (window size, fullscreen and scaling come from settings.ini; `--size 1920x1080`, `--fullscreen`,
`--window`, `--scale` override them). Keys: F1/F2/F3 sharp/smooth/pixel scaling, F11 fullscreen, F4 original/upscaled art, Esc puts down the Air Ratchet or opens the menu (Resume, Settings, Quit); changes are saved. The SETTINGS button on the sign-in screen and the Esc menu open the settings panel. Its Game switch picks Enhanced (default) or Original, which puts every change in its Changes list back the way the original game played (src/changes.cpp: keep it up to date).
Player folder: `userdata/` next to the program if it exists (portable), else `~/.local/share/gearhead-rebuild/Gearhead Garage/`
(Windows: %APPDATA%). The asset pack is found in `assets/` next to the program, or `assets/out` from the current folder. Checks without a screen use `--frames N --screenshot out.bmp`
under `xvfb-run` (software Vulkan via Mesa lavapipe in the cloud).
