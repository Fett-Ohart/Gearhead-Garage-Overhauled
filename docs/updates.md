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
