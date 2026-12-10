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
