# For Fett's Claude (Tuesday, Dec 22): what still needs fixing or shipping

Written Dec 18 by the cloud threads that covered for Fett (bug checks and fixes only). Read this with
`HANDOFF-NOTES.md`. Each item says where the details are. Nothing here was changed in the game unless it says so.

## 1. Never shipped: the sharp 4x art (highest priority)
- **Problem (verified):** no release (1.0, 1.1, 1.2, 1.3) has the 4x upscaled 2D art from part 2.2
  (`hd/gfx/Gfx24/...`: fonts, pointers, screens, buttons, overlays), and none has the upscaled car, decal or job
  textures. Only `hd/gfx/Gfx24/pointers/sparkplug.png` made it in. So players see the 640x480 art blown up: blocky
  text, blocky pointers. The UI styles' pointers (`skins/<id>/gfx/Gfx24/pointers`) are blocky too, because
  `tools/skins/make_skins.py` builds them from the pack and, with no hd copy, scales the originals up with NEAREST.
- **Cause:** `tools/build_assets.py` / `tools/sharedpack.py` never run `tools/upscale_art.py finish`. The upscaled
  output lived only in Fett's `upscaled-out-1.zip` / `-2.zip`, which never made it into the build.
- **Done:** the 103 `gfx/Gfx24` pictures were rebuilt in the cloud (realesrgan-ncnn-vulkan, model
  realesrgan-x4plus-anime, 4x, CPU through Mesa lavapipe, about 45 minutes), and the 52 style pointers were
  rebuilt from them. The file is `pixelated-text/sharp-ui-art.tar` in the project files (`hd/` + `skins/`, 70 MB,
  sha256 next to it). Untar it into the pack root before packing the next patch. Fett's own sparkplug pointer is
  left as it was. The user chose to ship only this part now.
- **Done:** `tools/package_portable.sh` now stops when the pack has no upscaled fonts, pointers or screens
  (`GH_NO_HD=1` packs without them on purpose).
- **Still to do:**
  - Upscaled car, decal and job textures. Use Fett's upscaled-out zips (`upscale_art.py finish`, plus `mix` for
    the 46 grainy textures), or rebuild them (about 15 hours on a 4-core cloud CPU, minutes on a GPU).
    Note: `wanted()` in upscale_art.py now matches about 25,000 car images (the new vehicles too); the original
    run was about 980. Decide which ones really need it.
  - Make the build put the hd art into the pack on its own, so a release can't miss it again.
  - Patch size: the UI art alone adds about 70 MB to a patch (1.3's was 26 MB).
- **Question for Fett:** the tiny font (9 px, used by the part hover card, "Back Right Fender / Poor $23") is too
  small for the upscaler and only gets a little better (R can read like A, $ like S). Should the hover card use
  the New Design lettering when New Design is on, like the rest of that screen? The user also asked about
  replacing the font in Overhauled mode. The suggestion was Oswald (already shipped in `ui/nd/fonts`, OFL), with
  Classic keeping the 1999 font. That's a look change, so it waits for Fett.

## 2. Waiting to merge: player-reported 1.3 bugs
- [PR 1](https://github.com/Fett-Ohart/Gearhead-Garage-Overhauled/pull/1) fixes two player reports: the door
  "assembly error" now says which tab the blocking part (Door Panels, Interior tab) is on, and a customer's
  voice stops when their box closes. Full tests passed (273,924 checks, 0 failed).
- Couldn't be reproduced, need a player screenshot: car lot shows black or gray; door bolts in odd places.
- Probably not the game: desktop gone after quitting on Windows (matches a known Wallpaper Engine problem).
- Feature idea for Fett: Escape > Quit asks "quit the game or go to the main menu".

## 3. Bug check pass 2 leftovers (21 fixes are already on main, commit aa5d404)
Full list: `gearhead/pass2-findings.md` in the project files. Still open:
- B13 (minor): the updater window freezes if closed while checking or downloading (waits for curl / worker.join).
- **Balance:** careless Standard players never close down (0 of 100 runs, target about 17). Owner is on target
  (22 of 100, target about 25). A balance change, so it waits for Fett.
- **Classic questions (Fett decides):** Santa Sleigh all year in Original vs. Classic pools dropping it; Order
  Missing and the Find box staying on in Classic; walking out of a job mid-way gives no refund (1999 rule?);
  the Classic/Overhauled switch allowed mid-job or mid-auction; jobs parked in other bays blocking story jobs after
  switching to Classic; "Closed for Good" locking the career in Classic too; Get a Job with a full lot in Classic.
- **Design list (not bugs):** Show Day prompt can pull you out of a job; shelf parts in a job's bin and the job
  budget; scrapping pre-job bin parts lowers job spending (can go negative); a hire can be placed in the bay you
  stand in; bills not shown on the Money sheet; no single-instance guard (and the Linux updater doesn't notice a
  running game); Windows file version says 0.6.0; no sound device means the game won't start; Bob/BOB photo
  folders collide on Windows; a phone call can pop up while you turn bolts; a won auction doesn't recheck cash;
  after Closed Down the lot views keep showing seized cars; in Classic, controller B/Start act as Esc and Esc quits.
- Passes 3 and 4 haven't started. The user decides when.

## 4. Housekeeping
- The leftover branch `release-transfer-1.3` is still on GitHub (the cloud can't delete branches).
- 1.4 notes should say the RESTART refund rule is Overhauled-only (Classic uses the 1999 rule).
- Known from before: some felt faces' mouths read as a mustache (e.g. Annie Barnes); felt portraits are framed too far out.
