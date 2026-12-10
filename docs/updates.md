# Official updates: what they contain

Source: https://www.gearheadgarage.com/updates.htm (files in `reference/updates/`, hashes in SHA256SUMS).

## File layout (all .upd files)
1. A tagged header: title, description, install folder (`<INSTALLDIR>\...`), size text, and the original build path (`G:\VMech\Net\Source\<name>.exe`).
2. A small embedded Windows helper program (29,184 bytes in the zip-type files).
3. The payload. Patch3, Santa and PatchD3D use a plain zip. Patch1, Patch2 and WinXP use another format (part 0.3).

Unpack the zip type with `python3 -I tools/unpack_zip_upd.py <file.upd> <out_dir>`.

## Zip-type updates compared with the patched game (gearhead.zip)
| Update | File | Linked date | Version in gearhead.zip | Result |
| --- | --- | --- | --- | --- |
| Crash Fix 1 (Patch3) | ghg.exe, 1,048,617 bytes, unpacked | 1999-12-01 | ghg.exe linked 2002-04-22 (XP patch, packed) | gearhead.zip is newer; Crash Fix 1 is superseded |
| GeForce256 Fix (PatchD3D) | d3d.vd, 192,512 bytes | 2000-03-24 | D3D.vd linked 2000-05-05, 171,008 bytes | gearhead.zip is newer; superseded |
| Santa + Reindeer (Santa) | santa.car, 1,045,683 bytes | 1999-12-22 | not present | Missing from gearhead.zip; added to the rebuild's car list |

## Custom-format updates (part 0.3, first look 2026-12-10)
- The "helper program" in Patch1, WinXP and Patch2 is the whole installer; the payload sits in its resources.
- **Patch1 (Updater Patch) and WinXP (Windows XP Support)** carry the same zip in resource RAW/102: Gearhead.exe (launcher, 2001-11-14) and mekupd.dll (updater, 2001-11-14). gearhead.zip still has the 1999 versions of both. Not needed by the rebuild engine, but kept for completeness. WinXP.upd does not contain the 2002 ghg.exe; that must come from GHGWinXPUpdate.exe or another source.
- **Patch2 (Service Pack 1)**, decoding deferred by Fett on 2026-12-10: resource RAW/101 is a second installer program (264 functions) with a 3.99 MB compressed overlay in an unknown format (not zip, not raw deflate). Decoding means porting its decompressor. gearhead.zip already has Data/Jobs/random.dat and the random-job code, so SP1 looks applied already.
Unpack with `python3 -I tools/unpack_installer_upd.py <file.upd> <out_dir>`.
