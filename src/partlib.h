// The parts LIBRARY (Enhanced): parts made once and fitted to many vehicles.
//
//   official library  <pack>/parts/library/<id>/part.json + part.gltf   (tools/parts/make_library.py, read only)
//   player's library  <userdata>/custom/partlib/<id>/part.json + part.gltf   (Model Creator part mode)
//   mount spots       <pack>/parts/cars/<car>/mounts.json  (the player's own: <userdata>/custom/parts/cars/<car>/)
//
// A library part is built in its own space: origin = the middle of the mount spot it attaches to, axes like a car
// (x to the back, y up, z to the right; 64 units = 1 m), sized for the spot's size reference. Its rules name ROLES
// (part names such as "Radiator", "Engine Block", "Trunk|Flatbed"), never a car's ids. Fitting it to a vehicle
// (fit_part) snaps it to that vehicle's spot, scales it to the spot's size, maps the roles to the vehicle's own
// part ids, takes an id from the kit ranges and checks the kind (car / bike); the result goes into the player's
// overlay of that vehicle (kit.h; for the player's own cars the same file is their own kit).
#pragma once

#include <array>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "assets.h"
#include "cardef.h"
#include "import.h"
#include "kit.h"
#include "math3d.h"
#include "model.h"

namespace gh {

enum class Fits { car, bike, both };
const char* fits_name(Fits f);  // "car", "bike", "both"

struct LibPart {
    std::string id;                      // folder name ("radiator", "my_hood_scoop")
    std::string name = "My Part";
    int region = 2;                      // tab: 1 engine, 2 body, 3 running gear
    float cost_min = 10, cost_max = 100;
    bool aftermarket = true;             // PD_CUSTOM: bought and fitted, not on the stock car
    Fits fits = Fits::car;
    std::vector<std::string> kinds;      // the vehicle types it fits, exactly (empty: by fits; kinds.h)
    std::string spot = "hood_top";       // the mount spot it attaches to
    Vec3 size{20, 10, 20};               // the spot size it was made for (scaled from this to each vehicle's spot)
    bool uniform = true;                 // scale the same on every axis (false: stretch to the spot's box; see axles)
    std::vector<std::string> swaps;      // stock parts it swaps with (mutex + counts as them for dependencies)
    std::vector<std::string> needs;      // fitted first (attach dependencies)
    std::vector<std::string> blocked_by; // can't be fitted together (mutex)
    std::vector<std::string> off_first;  // must come off before this one (remove dependencies)
    std::vector<std::string> covers;     // must come off before these (patched onto them)
    std::vector<std::array<float, 3>> bolts;  // on the part, in part space
    std::string mesh;                    // its node name in a car ("$hoodscoop"); empty: tab prefix + id
    // Class accessories (tools/parts/make_accessories.py; all additive, empty / off for older parts):
    std::vector<std::string> classes;    // vehicle classes / tags it fits (any one is enough; checked after kinds)
    std::string slot;                    // parts of one slot never go on together ("hood_scoop", "front_bar"...)
    std::vector<std::string> clashes;    // other slots it can't share the vehicle with (a fifth wheel vs a bed cover)
    std::vector<std::string> slot_with;  // roles of the vehicle's own parts that count as this slot ("Hood Scoop")
    std::string conform;                 // "top": follows the body's top surface, "side": its sides; "" rigid
    float conform_band = 0;              // conform: how far up (part units) the shift fades out; 0 = the whole part
    // scale "axles": the front half sits on the front axle, the back half on the rear, each side on its side, all
    // scaled by the wheel size (spot height); "pairs": the left half on the left end of the spot, the right on the
    // right, scaled by the spot's length and height. Pieces must not cross the middle. "wheel": the size of the
    // vehicle's own wheels (made for a 49-unit wheel) standing on the bottom of the spot; "spare": the same, centered
    // on the spot (a spare carrier). "" = uniform / fit.
    std::string anchor;
    int id_hint = -1;                    // id to use when free (universal accessories keep 180-189 / 1080-1089)
    bool universal = false;              // an any-car accessory (ids 180-189 / 1080-1089)
    int special = 0;
    std::string from;                    // where it came from ("Mustang kit")
    nlohmann::json model;                // player's parts: the Model Creator pieces, to open it again
    // Wheels and stance (stance.h; kit entries "sizes", "stripe", "stance_step"), carried onto the fitted part:
    bool sizes = false;                  // a tire that comes in Stock / Big / Huge and Normal / Wide
    std::string stripe;                  // a whitewall tire's stripe style (tyregen.h stripe_styles)
    std::string stance_step;             // a stance kit: "slammed", "lowered", "lifted", "biglift"
    // A tire made in the Model Creator's tire maker (tyregen.h TireSpec json): opened again as the maker, not shapes.
    // tire_set: the id the four wheels' parts share ("<tire_set>_fl", "_fr", "_bl", "_br").
    nlohmann::json tire;
    std::string tire_set;
    // Where it was read from (not saved): official (pack parts/library/<id>/) or the player's (custom partlib/<id>/).
    bool official = false;
    std::string folder;                  // pack-relative folder with a trailing '/'
};

nlohmann::json lib_part_to_json(const LibPart& p);
bool lib_part_from_json(const nlohmann::json& j, LibPart& out, std::string& error);
std::string lib_mesh_name(const LibPart& p);  // p.mesh, or the tab prefix + id
// Every library part: the official ones (pack), then the player's (custom, may be nullptr), each sorted by name.
std::vector<LibPart> list_library(const AssetPack& pack, const AssetPack* custom);
// The part's mesh in part space.
bool load_lib_mesh(const AssetPack& from, const LibPart& p, Model& out, std::string& error, bool upscaled = false);
// "My Hood Scoop" -> "my_hood_scoop", made free against the folders in <custom_root>/partlib.
std::string free_lib_id(const std::string& custom_root, const std::string& name);
// Writes <custom_root>/partlib/<p.id>/part.json + part.gltf (+ .bin, pictures); mesh in part space. Sets p.folder.
bool save_lib_part(const std::string& custom_root, LibPart& p, const ImportedModel& mesh, std::string& error);

// ---- mount spots

struct MountSpot {
    std::string name;
    Vec3 pos;                 // the middle of the spot, car space
    Vec3 rot;                 // degrees about x, then y, then z (part space -> car space)
    Vec3 size{1, 1, 1};       // the size reference: the box a part made for this spot fills
    bool mirror = false;      // the part is mirrored left <-> right (z) before turning
    std::string from;         // kit / node / guess
};
struct BodyScan;  // the body's outside surfaces (add_body_spots), for parts that conform to them
struct VehicleMounts {
    std::string car;
    std::string kind = "car"; // "car" or "bike" (the bike thread adds bike spots: wheel_f, wheel_r, tank, handlebars...)
    std::vector<MountSpot> spots;
    std::vector<std::string> classes;          // vehicle classes / tags (vehicle_classes; filled with the body spots)
    std::shared_ptr<const BodyScan> body;      // null: no scan (conforming parts stay rigid)
    const MountSpot* spot(const std::string& name) const;
};
// Spot names the Model Creator offers (cars, then bikes).
const std::vector<std::string>& known_spots();
nlohmann::json mounts_to_json(const VehicleMounts& m);
bool mounts_from_json(const nlohmann::json& j, VehicleMounts& out);
// The vehicle's spots: the player's own mounts.json (custom), else the pack's, else a guess from its model and
// parts (guess_mounts, with the pack's parts/library/spots.json). False only when there is nothing at all.
// body: also measure the vehicle (add_body_spots) so class accessories find their spots, classes and surfaces.
bool load_mounts(const AssetPack& pack, const AssetPack* custom, const std::string& car, VehicleMounts& out,
                 bool body = false);
// Best-effort spots of a vehicle without a mounts.json: wheels, exhausts, hood, trunk and roof from its own nodes,
// the rest carried over through an anchor (engine block, carb, hood, trunk, roof, windows or the whole car) by the
// recipe in parts/library/spots.json.
VehicleMounts guess_mounts(const Model& model, const CarDef& def, const nlohmann::json& recipe);
// Body spots for class accessories, measured on the vehicle's own stock body (top / side / end surfaces scanned on a
// grid; known_spots lists them). Each is a box in the vehicle's own space, turned half round on a vehicle built facing
// +x (the bikes). wheels / arches / rockers span axle to axle (scale "axles"), the rest sit on the surface they are
// named for. Spots the vehicle already has are kept. Also fills m.body and m.classes (vehicle_classes with the pack's
// parts/library/classes.json). False if nothing was added.
bool add_body_spots(const AssetPack& pack, const Model& model, const CarDef& def, VehicleMounts& m);
// The classes and tags a vehicle answers to: car.json "class" and "tags", its type and group (car, bike, rig...),
// its era by year (antique, classic, older, modern) and the shipped table parts/library/classes.json (body style
// and use: sedan, coupe, pickup, suv, van, semi...). Lower case, sorted, no repeats.
std::vector<std::string> vehicle_classes(const AssetPack& pack, const CarDef& def);
// The class check: an empty classes list fits everything. why: the reason when it doesn't fit.
bool part_fits_classes(const LibPart& p, const std::vector<std::string>& vehicle, std::string* why = nullptr);
// part space -> car space for a spot (scale: per axis). Normals: fit_normal.
Vec3 fit_point(const MountSpot& s, Vec3 scale, Vec3 p);
Vec3 fit_normal(const MountSpot& s, Vec3 scale, Vec3 n);
Vec3 fit_scale(const LibPart& p, const MountSpot& s);  // spot size / part size (uniform: their geometric mean)

// ---- roles and ids

// "351 V8 block" -> {"block"}, "Rear Windshield" -> {"back", "windshield"}: the words a role is matched by.
std::vector<std::string> role_words(const std::string& name);
// The vehicle's part for a role: exact words first, then the part whose name has every word of the role with the
// fewest others (stock before aftermarket). "A|B": the first alternative found. -1 if none.
int find_role(const CarDef& def, const std::string& role, int skip_id = -1);
// A free id for a new part on this vehicle: hint when free and fitting, else the region's kit range (engine 60-99,
// body 160-199, running gear 1060-1099, then 1100-1139, the tires and rims range); 180-189 / 1080-1089 only for
// universal accessories. A hint in 1200-1299 (the class accessories' range, any tab) is kept when free, else the
// next free id there. -1 if full.
int alloc_kit_id(const CarDef& def, int region, bool universal, int hint = -1);
uint64_t free_mutex_bit(const CarDef& def);  // the lowest free bit; 0 if all 64 are used
bool fits_kind(Fits f, const std::string& kind);  // by the type's built-in behavior (an ATV takes car parts)
// The whole check: the part's own kinds list, else fits, and tires/wheels only on types of their family. why: the reason.
bool part_fits_kind(const LibPart& p, const std::string& kind, std::string* why = nullptr);
bool wheel_part(const LibPart& p);

// ---- fitting

struct FitResult {
    bool ok = false;
    std::string why;               // when not ok (no spot, wrong kind, missing needed part, no free id)
    PartDef part;                  // the new part, car space (kit = true)
    std::vector<KitPatch> patches; // changes to the vehicle's other parts (mutex bits, remove first)
    ImportedModel meshes;          // car space, named part.mesh
    bool replaces = false;         // takes the place of a kit / overlay part with the same name (its id)
};
// mesh: the library part's mesh (part space). def: the vehicle's merged parts (load_merged_cardef).
// lib: the whole library, so slot rules find the vehicle's parts of the same slot (nullptr: slots ignored).
FitResult fit_part(const LibPart& lp, const Model& mesh, const CarDef& def, const VehicleMounts& mounts,
                   const std::vector<LibPart>* lib = nullptr);
// Every class accessory (a library part with classes) that suits the vehicle, fitted one after another into def
// (each sees the ones before: ids, slot bits). Returns the fitted parts and the reasons the others were left off.
// A class accessory spot inside the cab (racing seats, cage, gauges, shifter, steering wheel, CB, dash cam): those
// accessories go on the INTERIOR tab.
bool inside_spot(const std::string& spot);
struct ClassFit { std::vector<FitResult> fitted; std::vector<std::pair<std::string, std::string>> skipped; };
ClassFit fit_class_accessories(const AssetPack& lib_pack, const std::vector<LibPart>& lib, const CarDef& def,
                               const VehicleMounts& mounts);

struct FitReport { std::string car; bool ok = false; int id = -1; std::string why; };
// Fits one library part to each vehicle and saves their overlays. car_pack: the pack each vehicle's car.json is in
// (the official pack, or custom for the player's own cars).
std::vector<FitReport> fit_to_vehicles(const LibPart& lp, const AssetPack& lib_pack, const AssetPack& pack,
                                       const AssetPack& custom, const std::string& custom_root,
                                       const std::vector<std::string>& cars);

}  // namespace gh
