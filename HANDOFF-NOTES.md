# Handoff notes (while Fett is away, Dec 17-22)

Work happens on `main` (Fett's call: no extra branches). Bug checks and bug fixes only.

## Where the bug check stands
- Fett's full deep check: **pass 1 done** (4535878e "Deep check pass 1", d5346292 "Pass-1 gap fixes").
- Dec 17: Fett asked for the in-progress fixes to ship now as **1.3**: a full game download with the updater
  inside, plus a `.ghpatch` so existing players' updaters still find it. After that, patches only.
- For 1.3 the user agreed to a lighter check: review of Fett's pass-1 fixes, the full unit tests, the updater
  tests, a start-up check of the Linux program and the AppImage. Passes 2-4 continue after 1.3 (for 1.4).

## What changed since 1.2
- Fett's pass-1 fixes (see the two commits above).
- ea7ca6d2 Sell Pile: parts held for an open job aren't counted or offered by the JunkYard counter (it could
  offer "$1 for 3 parts" and take none) or by a customer (a parked job's part could be sold, then come back
  with RESTART). Test: sellpile_open_job_parts_wait_for_the_job.
- 91cccfda StoreRoom: repairing the open job's part counts as job spending, so RESTART refunds it and the budget
  sees it. Test: storeroom_job_part_repair_and_scrap_count_as_job_spending.
- tools/updater/history.json: 1.3 notes.

## Tested
- Linux unit tests with the shipped 1.2 asset pack (GH_ASSETS=<1.2 folder>/assets): 273,902 checks, 0 failed.
  Without an asset pack about 124 tests fail only because they can't find the pack.
- Updater tests: 43 checks, 0 failed.
- Linux program and AppImage start, show the intro and close normally under xvfb.

## How 1.3 was packed (no files from Fett needed)
- The 1.0 release archive is in git history (commits baa1b2a7 + 3e54485b on the temporary-transfer branch,
  pieces p00.000-014 then p01.000-013; sha256 matches c/SHA256SUMS).
- The published v1.1 and v1.2 `.ghpatch` files were downloaded from GitHub Releases and applied with
  `gh_updater --payload <file> --apply --dir <folder>`, giving the exact 1.1 and 1.2 folders, and
  `make_patch.py --hash-list` gave 1.0/1.1/1.2.sha256 from them.
- AppImage: runtime reused from the 1.2 AppImage (first 944,632 bytes), new squashfs (zstd, 128 KB blocks)
  with the new program.

## Decisions for Fett
- Classic mode RESTART: since pass 1, RESTART refunds only the job's own spending in Classic too. The 1999 game
  put cash back to what it was when the job began (which also undid any other buy or sale made meanwhile).
  Keep the new rule in Classic, or go back to the 1999 rule there?
- Decal buys during a job don't count toward the job budget or come back with RESTART (the decals stay in
  your stock). Probably right, but it changed with pass 1.

## Open
- Passes 2-4 of the deep check (lenses: platforms and locked states; settings, saves and text; feature by
  feature) still to run, then 5-8 only as the rules call for.
- Pushing needs GitHub linked to Claude with push access to Fett-Ohart/Gearhead-Garage-Overhauled.

## Pixelated text and pointers (found Dec 18, after 1.3)
- Verified: no release (1.0 through 1.3) carries the 4x upscaled 2D art (`hd/gfx/Gfx24/...`: fonts, pointers,
  screens, buttons, overlays). Only `hd/gfx/Gfx24/pointers/sparkplug.png` is there. So players get the 640x480
  originals blown up, and the UI styles' pointers (`skins/<id>/gfx/Gfx24/pointers`, made by tools/skins/make_skins.py
  from the pack) came out blocky too. Car, decal and job textures are also missing their upscaled copies.
- Rebuilt in the cloud with the same upscaler and model Fett picked (realesrgan-ncnn-vulkan, realesrgan-x4plus-anime,
  4x, CPU via lavapipe, about 45 min): all 103 `gfx/Gfx24` pictures, then the 52 style pointers redone from them.
  Kept in the project files as `pixelated-text/sharp-ui-art.tar` (`hd/` + `skins/`, 70 MB); untar it into the
  pack's root before packing the next patch. Fett's own sparkplug pointer is left as it was.
- In-game check (1.3 Linux program, xvfb): pointers are smooth now. The tiny font (9 px tall, used by the part
  hover card) is too small for the upscaler: it is only a little better (R can read like A). Question for Fett:
  should the hover card use the New Design lettering when New Design is on, like the rest of that screen?
- tools/package_portable.sh now stops when the pack has no upscaled fonts/pointers/screens (GH_NO_HD=1 to pack
  without them on purpose).
- Still open: upscaled car, decal and job textures (about 15 hours on this CPU, or Fett's upscaled-out zips).
