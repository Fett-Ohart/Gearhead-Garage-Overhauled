# Parts log

Each part is one checkpoint (Git tag `part-X.Y`). Newest first.

| Part | Date | What | Status |
| --- | --- | --- | --- |
| 1.4 | 2026-12-11 | Screens and buttons (src/ui.*): 45 buttons on 7 screens with positions pulled from the game code (tools/extract_ui.py -> data/ui/screens.json, see docs/ui.md). Up/down/disabled art, tabs, click sound; moving between sign-in, credits, workshop, car lot, junkyard, auction and catalog works; other buttons are placeholders. 136 checks pass, sanitizer clean over a scripted tour of every screen, Windows .exe builds. See docs/screens-preview.png | done |
| 1.3 | 2026-12-11 | 2D drawing (src/draw2d.*) on SDL's GPU renderer (Vulkan): original screens placed in 640x480 coordinates, fitted 4:3 with side bars, drawn at full window resolution; sharp (default), smooth and pixel scaling (F1-F3); black-keyed pointers; mouse mapped to 640x480. Preview flips through the 20 full screens (Left/Right). Tests: exact pixel placement at 3x, transparency, coordinates; 51 checks pass, sanitizer clean, Windows .exe builds. See docs/scaling-preview.png, docs/workshop-4k-preview.png | done |
| 1.2 | 2026-12-11 | Asset pack loader (src/assets.*: PNG/JPG/BMP via stb_image, JSON via nlohmann/json, WAV via SDL). Game refuses to start without a built pack. Converters fixed to write strict JSON (NaN -> null); assets/out rebuilt with MANIFEST.txt. Tests: 32 checks pass, full load of all 1,090 images, 355 JSON and 166 sounds clean under sanitizers | done |
| 1.1 | 2026-12-11 | Code project (CMake, C++20, SDL3 3.4.8 built in statically). Window at any size on SDL3 GPU (Vulkan), tested at 640x480, 1920x1080, 3840x2160 and fullscreen; screenshots via --screenshot. Windows .exe cross-builds (system DLLs only). Unit tests pass; sanitizer run clean | done |
| 0.7 | 2026-12-11 | One command (tools/build_assets.py) rebuilds the whole asset pack in about 1 minute: 1,795 files, 167/167 cars, 0 errors. Fresh build matched parts 0.2-0.6 (all differences were only storage-added C2PA tags) | done |
| 0.6 | 2026-12-10 | Decals (5 packs), jobs (8 packs + random.dat), mechanics, sounds (83 WAV x2), scenes (23 files) converted (tools/convert_tagged.py). See docs/formats.md, docs/decals-jobs-preview.png | done |
| 0.5 | 2026-12-10 | All 167 cars (incl. Santa) converted to glTF + PNG + car.json (tools/convert_car.py). See docs/formats.md, docs/cars-preview.png | done |
| 0.4 | 2026-12-10 | Gfx24.dat + Gfx8.dat unpacked (tools/unpack_gfxdat.py, cLib!317 format) and converted to PNG, 91 images each. See docs/formats.md, docs/gfx24-preview.png | done |
| 0.3 | 2026-12-10 | Installer-type updates: Patch1 + WinXP unpacked (tools/unpack_installer_upd.py, newer launcher + updater). Service Pack 1 decoding deferred (Fett's choice; SP1 looks already applied in gearhead.zip) | done |
| 0.2 | 2026-12-10 | Zip-type updates unpacked (tools/unpack_zip_upd.py) and compared; Santa car missing from gearhead.zip, the other two already superseded. See docs/updates.md | done |
| 0.1 | 2026-12-10 | Project folder, Git history, 7 of 8 update files copied in (GHGWinXPUpdate.exe not needed: it only bundles Patch1 + WinXP) | done |
