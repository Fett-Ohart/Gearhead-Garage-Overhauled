# Handoff notes (while Fett is away, Dec 17-22)

**Start with `FOR-FETT-TUESDAY.md`:** everything found Dec 18 that still needs fixing, shipping or a decision.

Work happens on `main` (Fett's call: no extra branches). Bug checks and bug fixes only.

## Where the bug check stands
- Fett's full deep check: **pass 1 done** (4535878e "Deep check pass 1", d5346292 "Pass-1 gap fixes").
- Dec 17: Fett asked for the in-progress fixes to ship now as **1.3**: a full game download with the updater
  inside, plus a `.ghpatch` so existing players' updaters still find it. After that, patches only.
- For 1.3 the user agreed to a lighter check: review of Fett's pass-1 fixes, the full unit tests, the updater
  tests, a start-up check of the Linux program and the AppImage. Passes 2-4 continue after 1.3 (for 1.4).

## Dec 18: 1.3 published; pass 2 done (for 1.4)
- 1.3 is live (full game download + .ghpatch). Classic RESTART back to the 1999 rule is on main for 1.4.
- Career bot work from claude/project-thread-ix16xy (7a7d6fe) merged; the bot can split a run over processes
  (GH_BOT_FIRST) and prints how many careers closed down at least once.
- Deep check pass 2 (platforms, locked states, Classic): 21 real bugs fixed, tests in tests/test_pass2.inc and the
  updater test. Full list, Classic questions and design notes: /mnt/project-files/gearhead/pass2-findings.md
  (project files). Highlights: Person Maker colors on Windows, random-job StoreRoom/Sell Pile marks mixing between
  bays, shelf parts lost on RESTART, Classic days billed at once on switching back, photos on Windows with ? in a
  name, dyno run landing on a loaded save or another bay's car, read-only game folder saving nothing, window bigger
  than the screen, auction ending during a stall, Get a Job with a full lot or Truck Yard, reward cars refused with
  free lot spaces, Order Missing price, a hire's job resetting your Parts Bin, held F11/F4/Esc repeating.
- Not fixed yet (minor): closing the updater mid-download waits for the download.
- 1.4 notes must say: the RESTART refund rule is Overhauled-only; Classic RESTART is the 1999 rule.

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
- (Settled Dec 17-18) Classic RESTART follows the 1999 rule; decal buys stay out of job spending.
- Classic questions from pass 2 are in pass2-findings.md (Santa Sleigh in Classic, Order Missing in Classic,
  walking out mid-job, switching modes mid-job, and more).

## Open
- Passes 3-4 of the deep check (settings, saves and text; feature by feature) still to run, then 5-8 only as
  the rules call for.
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
