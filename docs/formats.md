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
  uses the car.json part tags (300-314). Ids must be new to the car and in 60-99 (engine), 160-199 (body),
  1060-1099 (running gear) or 1100-1139 (running gear: tyres and rims); others are skipped. `stands_for`: a fitted part counts as these parts for attach
  dependencies (a performance radiator meets "needs the radiator"). Patches change official parts:
  `{"id", "mutex" (OR'd in), "remove_dep" (appended, known ids only), "amea"}`.
- parts.gltf/.bin: one node per kit mesh, named like the record's mesh, in car space. Custom parts start hidden.
  Material "Rubber" is drawn matte. Kit records may also name the car's own unused meshes (Mustang: $nitro, $Nithose).
- Used only while settings.updated() (set_parts_kit). The Model Creator always loads without it; the Car Editor shows
  an official car's kit (and the player's overlay, below) as add-on parts while it is on.
  Saved cars carry "kit": true once the stock kit parts were fitted, so old saves get them once, at condition 3.

## Player overlay (custom/parts/cars/<car>/, Enhanced only)

The player's own parts and changes for an OFFICIAL car, in `<userdata>/custom/parts/cars/<car>/` (the user pack, the
same pack as the player's cars and remodels): same files and format as a kit (`parts.json` + `parts.gltf`/`.bin` +
`texNN.png`), plus `"removed": [ids]`. Written by the Model Creator's FIT CARS and the Car Editor's add-on parts, both
through the same calls (open, change, save), so neither wipes the other's entries. Merged AFTER the shipped kit, once,
by load_cardef (apply_overlay) and load_model (add_overlay_meshes) while the kit switch and the overlay pack are on;
Original hides kit and overlay alike. The overlay holds only the player's additions and changes.

- parts: full car.json part records (tags 300-314) + `stands_for`. An id the car already has as a kit part replaces
  it (record, and its mesh by node name); a new id in the kit ranges (60-99 / 160-199 / 1060-1099) adds a part;
  official ids and others are skipped (official car.json parts are never replaced or hidden).
- removed: shipped kit part ids hidden from the car, with their meshes, and their ids taken out of every other part's
  attach / remove dependencies and stands_for. Official ids are ignored. An id both removed and given as a part is
  the part (overlay_put takes it out of removed).
- patch: `{"id", "mutex", "remove_dep", "amea"}` OR'd / appended like the kit's (FIT CARS: a swap group, "covers");
  with `"set": true` mutex and remove_dep REPLACE the part's own (the Car Editor's changes to an official part's
  rules, which may take a swap away). remove_dep keeps only ids the car has.
- parts.gltf: one node per mesh, car space, the node's origin at the part's pivot. A node replaces a kit mesh of the
  same name (also the car's own unused art a kit part uses), never an official part's mesh, or adds one (a fitted
  part, a copied part "<mesh>_2"). Aftermarket parts start hidden. Parts only changed in their fields keep the
  shipped meshes.
- The player's own cars (read from the user pack itself) never take an overlay: for them parts/cars/<car>/ in the
  same pack is the car's own kit (what FIT CARS gives them), merged once by the kit path. The Car Editor changes their
  car.json directly.
- Old saves: a part the overlay hides drops out of the car on load (Auto::set_fitted skips unknown ids); the save
  keeps naming it, so restoring the part brings it back. Stock parts added by an overlay are not fitted to cars
  already given their kit (OwnedCar.kit).

One API in `src/kit.h`:

| Call | What |
| --- | --- |
| `load_shipped_kit(pack, car, KitDoc&)` / `load_overlay(custom, car, KitDoc&)` | read one kit file |
| `merge_kit(def, kit)` / `merge_overlay(def, overlay, keep_removed)` | merge into a CarDef (kit first, then overlay); keep_removed: the Car Editor's view |
| `drop_kit_parts(def, ids)` | kit parts out, with every rule naming them |
| `load_merged_cardef(pack, custom*, car, def, err)` | official + kit + overlay whatever the switches say |
| `set_overlay_pack(&custom)` / `overlay_pack()` / `takes_overlay(car_pack, custom)` | the game's Enhanced switch (nullptr in Original); own cars never |
| `apply_overlay(custom, car, def)`, `add_overlay_meshes(pack, custom, gltf_rel, model, upscaled, keep_removed)` | the hooks load_cardef / load_model call (the Car Editor: keep_removed, to show taken-out parts) |
| `open_overlay(custom_root, car, PlayerOverlay&)` | the overlay to edit: KitDoc + every mesh (car space) |
| `overlay_put(o, part, meshes, patches)` | add, or replace by id (a shipped kit id replaces the kit part); empty meshes keep the old ones |
| `overlay_remove(o, id)` | drop the player's part (its meshes and rules naming it); a shipped kit id goes into removed |
| `overlay_take_out(o, id)` / `overlay_restore(o, id)` | hide a shipped kit part (the player's version of it dropped) / un-hide it |
| `save_overlay(custom_root, o, err)` / `reset_overlay(custom_root, car, err)` | write it (empty: files deleted) / back to the shipped kit; both refresh the custom MANIFEST and keep the player's mounts.json |
| `same_part(a, b)`, `model_to_meshes(model, only)`, `add_patch(patches, p)` | helpers |

The Car Editor (editor.h) opens an official car with merge_kit + merge_overlay(keep_removed) and on SAVE does
open_overlay + `CarEditor::apply_changes` (only what changed since it was opened: overlay_put for changed / copied
add-ons, moved ones with their meshes from the shown model; overlay_remove for deleted ones; overlay_take_out /
overlay_restore; "set" patches for official parts) + save_overlay. RESET ADD-ONS is reset_overlay.

## Parts library (parts/library/<id>/, custom/partlib/<id>/, Enhanced only)

Parts made once and fitted to many vehicles. Official: `<pack>/parts/library/<id>/` (built from data/parts/library by
build_assets.py; tools/parts/make_library.py makes it from the 5 kits, one entry per part type). The player's:
`<userdata>/custom/partlib/<id>/` (Model Creator part mode). Each holds `part.gltf`/`.bin` (+ pictures), the mesh in
PART SPACE: origin = the middle of its mount spot, car axes (x to the back, y up, z to the right, 64 units = 1 m), and
`part.json`:
`{"format": 1, "id", "name", "tab": "engine|body|running_gear", "price": [min, max], "aftermarket", "fits":
"car|bike|both", "spot", "size": [x, y, z] (the spot size it was made for), "scale": "uniform|fit", "mesh" (node
name), "id_hint", "universal", "special", "swaps", "needs", "blocked_by", "off_first", "covers", "bolts": [[x, y, z]]
(part space), "from", "model" (player parts: the Model Creator pieces)}`.
Rules name ROLES (part names; `"A|B"` = the first found): `needs` -> attach deps (missing = can't fit), `off_first`
-> remove deps, `covers` -> patches making those parts wait for this one, `swaps` -> a shared mutex bit + stands_for,
`blocked_by` -> a shared mutex bit. Roles match by words (`role_words`: case, plurals, rear = back, muffler = exhaust,
flatbed = trunk, any "... block" = Engine Block).

Fitting (`fit_part` in src/partlib.h): kind check (`fits` against the vehicle's kind), the spot must exist, mesh and
bolts are moved by the spot (mirror z, scale = spot size / part size per axis or their geometric mean, turn by `rot`,
move to `pos`), roles -> the vehicle's ids, id = `id_hint` if free else the region's kit range (engine 60-99, body
160-199, running gear 1060-1099; 180-189 / 1080-1089 only for universal accessories), new mutex bits where a swapped
part has none. A part with the same name as a kit or overlay part takes its id and node (replaces it); an official
part of the same name stops it. `fit_to_vehicles` fits one part to many vehicles and saves each overlay. The kit
pipeline does the same fitting in Python (tools/parts/fitlib.py, called by make_kit.py after the car's spec), so
library parts can ship inside the kits.

Tyres and rims (tools/parts/wheels.py + make_wheels.py, 40 library parts `<front|back>_<left|right>_<tyre|rim>_<key>`):
per wheel position 5 tyres (whitewall, letters, allterrain, slick, lowpro) and 5 rims (steel, chrome5, wire, mag, alloy),
spot wheel_fl/fr/bl/br, made for a 48 x 48 x 18 spot (outer face at -z on the left, +z on the right) and scaled per
axis ("fit"). Rules: a rim swaps with "<Pos> Wheel" (its mutex bit; the car's stock, custom and sport wheels all
share it), needs "<Pos> Brake", has 5 lug-nut bolts; the other rims also swap with "<Pos> Steel Hubcap Rim" (stand in
for it). A tyre needs "<Pos> Steel Hubcap Rim" (so any rim), covers the 5 rims (they wait for it), shares one new
mutex bit with the other tyres of its position (blocked_by the whitewall), no bolts. All aftermarket. id_hint 1100 +
10 * position (fl, fr, bl, br) + style (rims 0-4, tyres 5-9). make_library.py leaves them in place.

## Mount spots (parts/cars/<car>/mounts.json)

`{"car", "kind": "car|bike", "spots": [{"name", "pos": [x, y, z] (middle, car space), "rot": [x, y, z] (degrees,
applied x then y then z), "size": [x, y, z] (size reference), "mirror", "from"}]}`. Official ones for all 14 cars
from make_library.py: kit cars take the box of the kit part on each spot (exact) and wheels/exhausts/hood/trunk/roof
from their nodes; other cars a guess carried over from a kit car through an anchor (`parts/library/spots.json`:
anchor + place inside it). The player's own (any vehicle) in `<userdata>/custom/parts/cars/<car>/mounts.json` win.
A vehicle without one gets the same guess at load (`guess_mounts`; wheels found by role too, "Left Front Wheel"; a car
built facing +x, front wheels at +x (cars made before MAKE CAR turned Model Creator cars to face -x like the
official cars), gets every spot turned 180 degrees about y and the recipe's places turned with it). No spot = it can't take a part needing it.
Car spot names: radiator, battery, engine, carb, fuel_pump, water_pump, plug_wires, headers, hood, hood_top, roof,
cab_roof, mirror, dash, seats_front, seats_back, trunk, trunk_lid, trunk_floor, antenna, windshield_f/r, headlights,
taillights, bumper_f/r, hitch, bed, light_bar, fuel_tank, side_pipes, nitrous_lines, suspension, exhaust_l/r,
wheel_fl/fr/bl/br. Bikes (kind "bike", their own spots, filled in by the bike work): wheel_f, wheel_r, tank,
handlebars, seat, fork, swingarm, exhaust.

## Model files: library parts (Enhanced)

A Model Creator model file may list `"library": [ids]`: official library parts that MAKE CAR fits onto each car it
makes (`write_model_car` with the library pack; `gh_remodel car` passes the asset pack), into the player's overlay of
that car (custom/parts/cars/<car>/). tools/carmodels/kit.py lists the 40 tyres and rims (`tyres_rims`), so the
code-made 2002-2010 cars get the same choices as the kit cars.

Model files are built facing +x (front wheels at +x, left at +z, like the starter car). MAKE CAR turns a car whose
front wheels (pieces named "... Front ...") are at +x, or whose wheels have no front/rear names, half round about y
(meshes, rule bolts, pivots, spin axes) so it faces -x like the official cars (`model_faces_plus_x`); bikes are left
as built. Bolts kept from the car editor on a car made again are in the made car's space and are not turned.

## Model files: piece pictures, rounded and crowned outlines

A piece may wear its own picture: `"picture": "<name>"` and `"uv": 0-3` (0 Fit: each face the whole picture by the
way it faces; 1 Front: seen along x, u across z, v down y; 2 Side: seen along z, u along x; 3 Top: seen from above,
the front at the top). The projection is in car space over the piece's box, and each face reads the right way round
from the side it looks to. The name is one of the model's pictures or a built-in one (`"Built-in: Headlight"`; the
Model Creator draws 13: Grille Mesh, Grille Bars, Headlight, Round Headlight, Tail Light, Licence Plate, Hubcap,
Alloy Wheel, Steel Wheel, Tyre Wall, Chrome, Door Handle, Badge). The model's pictures are listed at the top level:
`"pictures": [{"name": "grille", "png": "<base64 of the file>"}, {"name": "plate", "file": "plate.png"}]` (png, jpg
or bmp bytes; `file` is a plain name beside the model file, read when the model is opened or made). The piece's
colour shades the picture; a piece with a picture is never painted; a Wheel wears it on its hub. MAKE CAR writes
each picture once into the car's folder as a texNN.png. In the Model Creator the piece panel's PIC button lists
the lay modes, No picture, the model's pictures, the built-in set and the files in `<userdata>/models/pictures`
(a file chosen is embedded in the model).

Outlines take `"edge"` (radius) and `"steps"` like boxes: the rim of the outer face (the one facing away from the
car's middle line; both faces on the line) turns down in a quarter round, so side panels read like pressed metal
with soft seams between them; the radius shrinks where the drawing is too tight. `"crown"` (degrees, outlines)
leans the outer face's normals out toward its rim so a flat panel shades like a gently curved one (corners stay put).
tools/carmodels/dress.py gives the code-made cars' side panels edge 2.6, 2 steps, crown 16, and draws their
pictures with tools/carmodels/art.py.
