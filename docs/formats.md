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
