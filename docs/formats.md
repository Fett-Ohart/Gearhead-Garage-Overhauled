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

## Parts kits (parts/cars/<car>/, Enhanced only)

Extra parts for an official car, kept beside it so its car.json stays untouched. Built from data/parts/cars/<car>/
in the repo by tools/parts/make_kit.py (one spec_<car>.py per car); build_assets.py copies them into the pack.

- parts.json: `{"car", "about", "parts": [{"record": [...], "stands_for": [ids]}], "patch": [...]}`. Each record
  uses the car.json part tags (300-314). Ids must be new to the car and in 60-99 (engine), 160-199 (body) or
  1060-1099 (running gear); others are skipped. `stands_for`: a fitted part counts as these parts for attach
  dependencies (a performance radiator meets "needs the radiator"). Patches change official parts:
  `{"id", "mutex" (OR'd in), "remove_dep" (appended, known ids only), "amea"}`.
- parts.gltf/.bin: one node per kit mesh, named like the record's mesh, in car space. Custom parts start hidden.
  Material "Rubber" is drawn matte. Kit records may also name the car's own unused meshes (Mustang: $nitro, $Nithose).
- Used only while settings.updated() (set_parts_kit). The Model Creator always loads without it; the Car Editor shows
  an official car's kit (and the player's overlay, below) as add-on parts while it is on.
  Saved cars carry "kit": true once the stock kit parts were fitted, so old saves get them once, at condition 3.

## Player kit overlays (<userdata>/custom/parts/cars/<car>/, Enhanced only)

The player's own changes to an official car's add-on parts (Car Editor; also meant for the part library / "fit to many"
tools), kept in the user pack (<userdata>/custom, the same pack as the player's cars and remodels). Same files as a
shipped kit, merged AFTER it, only while the kit is on (Original hides kit and overlay alike). Cars read from the user
pack itself (the player's own cars) never take an overlay. Code: src/kit_overlay.h/.cpp.

- parts.json: `{"car", "about", "parts": [{"record": [...], "stands_for": [ids]}], "removed": [ids], "patch": [...]}`.
  - parts: full car.json part records (tags 300-314). An id the car already has as a kit part (shipped or earlier
    overlay) replaces that part; a new id in the kit ranges (60-99 / 160-199 / 1060-1099) adds a part; official ids
    and other ids are skipped. Records are complete, not deltas.
  - removed: shipped kit part ids hidden from the car. Their meshes are left out of the model and their ids are taken
    out of every other part's attach / remove dependencies and stands_for. Official ids are ignored.
  - patch: `{"id", "mutex"?, "remove_dep"?}` on official parts, SET (not OR'd / appended like the shipped kit's
    patches): what an add-on's swap rule did to an official part. remove_dep keeps only ids the car has.
- parts.gltf/.bin + texNN.png (written by import.cpp's write_car_model): one node per mesh, in car space, the node's
  origin at the part's pivot. A node replaces the car's or the shipped kit's mesh of the same name (a moved / sized
  part), or adds one (a copied part, "<mesh>_2"). Parts whose record says aftermarket start hidden. Only parts that
  were moved, copied or already had overlay geometry are written; the rest keep the shipped meshes.
- Old saves: a part the overlay hides drops out of the car on load (Auto::set_fitted skips unknown ids); the save
  keeps naming it (save_mech keeps parts the part list doesn't know), so restoring the part brings it back. Stock
  parts added by an overlay are not fitted to cars already given their kit (OwnedCar.kit).

API (kit_overlay.h; the part library thread should write through the same calls):
- `struct KitOverlay { car; parts; removed; patch; meshes; empty(); to_json(); }`, `overlay_from_json(json, car, out)`.
- `overlay_dir(car)` = "parts/cars/<car>/"; `set_overlay_pack(const AssetPack*)` / `overlay_pack()` (main sets the
  user pack once; the kit switch does the gating).
- `load_overlay(user_pack, car, out)`: parts.json + the node names of parts.gltf (out.meshes).
- `merge_kit_overlay(CarDef&, const KitOverlay&)` (game form) and `merge_kit_overlay(json& car_doc, ov, removed_out)`
  (car.json form, the editor's; removed records stay in the document), `merge_shipped_kit(json& car_doc, kit_json)`,
  `drop_parts(CarDef&, ids)`.
- Hooks: `apply_kit_overlay(pack, folder, def)` (called by load_cardef after apply_parts_kit) and
  `add_overlay_meshes(pack, gltf_rel, model, upscaled, keep_removed)` (called by load_model after add_kit_meshes;
  the Car Editor calls it with keep_removed = true to show taken-out parts).
- `save_overlay(user_root, ov, const Model* meshes, error)`: empties the folder, writes parts.gltf from the nodes in
  ov.meshes taken from the given model, then parts.json; an empty overlay just removes the folder.
  `reset_overlay(user_root, car, error)`: removes it. After either, rewrite the user pack's MANIFEST
  (editor.h write_custom_index) and reopen it.
- Merge order between tools: an overlay is per car and whole; a tool should load_overlay, change it, save_overlay
  (the Car Editor rebuilds the whole overlay from its document on SAVE, measured against the shipped kit).
