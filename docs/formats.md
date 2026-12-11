# File formats

## .dat archives ("cLib!317"): Gfx24.dat, Gfx8.dat
Read by ghg.exe around 0x47e320 (header check) and 0x47e5c0 (open file). Unpacker: `tools/unpack_gfxdat.py`.
- Text banner ("This is an internal binary data file...") ending in a NUL.
- 16 bytes: the two 8-byte halves XOR to `cLib!317`. The first directory entry follows.
- Directory entries, 0x13c bytes each, chained by "next" offset. Each is XORed with a 1024-byte keystream
  (built by 0x47d2a0 from the fixed string at 0x4f1708), then dwords 0..6 are XORed with dwords 0x48..0x4e.
  Fields: flags (1 = 64-bit block cipher, 2 = zlib), data offset, stored size, real size, next entry, name at 0x1c.
- The first entry is a marker called "the lstream header", not a file.
- File data: block cipher if flags&1 (not used by Gfx24/Gfx8; the tool runs the game's own cipher code by
  emulation, untested so far), then keystream XOR, then zlib if flags&2.

Contents: 91 images each. Gfx24 = 24-bit TGA, Gfx8 = 8-bit paletted TGA of the same screens. Screens, buttons
(up/dn states), fonts, pointers, overlays, splash. Converted to PNG in `assets/out/gfx/` by `tools/tga_to_png.py`.

## .car files (cars, Data/Cars)
Converter: `tools/convert_car.py` (one car) and `tools/convert_all_cars.py` (folder). Output per car in
`assets/out/cars/<file>/`: `<file>.gltf` + `.bin` (glTF 2.0, one node per mesh with its transform),
`texNN.png`, and `car.json` (textures, materials, meshes, and every part record with all fields).
Quick check render: `tools/preview_gltf.py`.

Tagged tree: each record is [u16 tag][u16 type][u32 length][data]; types 0x8000 container, 0x2000 int,
0x4000 float, 0x6000 string, 0x0000 raw. Root tag 1 > tag 100 (car).
| Tag | Meaning |
| --- | --- |
| 201 | car display name |
| 202 | texture: 400 source file name; 402 > 1000 width, 1001 height, 1002 bits (8 paletted / 16 RGB565), 1003 pixels, 1004 palette |
| 203 | material: 600 name, 601 colour (3 floats), 608 texture index; "MultiMatPaint" = player paint |
| 204 | mesh node: 700 name, 701 node index, 702 position, 703-705 rotation rows, 706 vertex count, 707 face count, 708 vertex (900 position, 901 normal, local to the node), 709 face (800-802 vertex indices, 803-805 uv as u,-v, 806 material) |
| 205 | "(*)" shine copy of the previous mesh using material SpecMat (chrome/gloss pass); not exported as geometry |
| 206 | part: 300 id, 301 name, 304 group name (matches a mesh name), 305/306 numbers (probably weight and price), 307 attached-to part ids, 308 holds part ids, 313 bolt positions, 314 fasteners |
Mesh name prefixes seen: `$` body panels, `#` engine parts, `^` chassis/running gear, `&` suffix unknown.
Meanings marked "probably" still need checking against the game code.

Result 2026-12-10: 167 of 167 car files converted (all from gearhead.zip plus the Santa car), 693 textures, 0 errors.

## .dpk / .jpk / .mek (decals, jobs, mechanics)
Same tagged tree as .car. Converter: `tools/convert_tagged.py` dumps any tree to JSON; any container holding
1000/1001/1002/1003 (width, height, bits, pixels) is saved as `imgNNN.png` beside it.
- `.dpk` decal packs (Data/Decals): root tag 2; each decal is tag 101: 1100 id, 1101 name, 1102 float,
  1103/1104 ints (meaning unknown), 1105 image. 75 decals in 5 packs (flags, neck, numbers, shapes, standard).
- `.jpk` job packs (Data/Jobs): root tag 4; 104 = customer images, 103 = job: 1700-1710 fields,
  1707 text lines (1800-1802), 1708/1709 requirements (1900-1902). 8 packs, 62 images.
- `.mek` mechanics (Data/0.mek): root tag 3; 102 records with strings such as "Chemical". mek.tmp is a same-size copy.
- `random.dat` (jobs): cLib!317 archive like Gfx24.dat, 58 JPG customer faces + 1 text file.

## Sounds and scenes
- Sound16.dat / Sound8.dat: cLib!317 archives, 83 WAV files each (16-bit and 8-bit versions), kept as WAV.
- Scenes.dat: cLib!317 archive, 23 files: 5 .3ds scenes (auction, carlot, jybody, jyengine, jyrgear), 11 BMP, 7 JPG.
  `tools/convert_3ds.py` turns each into scenes/<name>/ (glTF + PNG + scene.json), Z-up -> Y-up.
  Objects must be placed by the keyframer's frame-0 values (pivot, position, angle-axis rotation with the
  angle negated, scale), not by the raw mesh data: the car lot's tarmac sits 330 units too high otherwise.
  Helper boxes are not drawn but listed in scene.json as markers: car_01..car_12 (car lot parking slots,
  rotated 180 degrees), CamFocus, play_01/02, BoundBox. Each scene also has one camera and usually one omni light.

## Strict JSON
All JSON written by the converters is strict JSON (`allow_nan=False`). Some car part records hold raw values
that read as NaN when taken as floats; those are written as `null`.
