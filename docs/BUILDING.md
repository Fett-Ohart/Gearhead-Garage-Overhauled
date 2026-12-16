# Building Gearhead Garage: Overhauled

Notes for building the game and its asset pack from source. For what the game is, see the [README](../README.md).

## Layout
- `reference/` – original inputs: official update files (the full patched game itself is not stored here)
- `tools/` – unpackers and converters
- `assets/` – converted asset pack (`assets/out/` is generated, not stored)
- `src/` – engine and hook DLL source (later phases)
- `docs/PARTS.md` – log of every part, one checkpoint each

## Checkpoints
Every part ends with a Git commit tagged `part-<phase>.<n>`. To go back to any part: `git checkout part-0.1`.

## Rebuilding the asset pack
One command rebuilds everything in `assets/out/` from a clean copy of the patched game (as a zip) and `reference/updates/`
(about 1 minute; needs Python 3 with pefile, unicorn and Pillow):

    python3 -I tools/build_assets.py [--zip path/to/gearhead.zip] [--out assets/out]

It writes `MANIFEST.txt` (sha256 of every output file). Note: files written into the project-files
storage get a C2PA provenance block added to JPG/PNG/WAV files afterwards, so their bytes (not their
pictures or sound) differ from a build on local disk.

## Landing a branch on the shared main
From your clone, with your branch committed:

    python3 -I tools/land_main.py [--build <build dir>] [--test "<command>"]

It takes the shared merge lock (one lander at a time), merges the shared main into your branch if needed (then the
American spelling sweep and the optional build/test), moves main, and checks 15 s later that the landing stuck. Every
landing is logged, and a later landing merges back any commit a race dropped. `--check` lists dropped landings.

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
