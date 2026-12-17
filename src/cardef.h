// A car's definition from its .car file (autodata.cpp in the original): its parts and how they fit.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <functional>
#include <string>
#include <vector>

#include "assets.h"
#include "model.h"

namespace gh {

enum class Region { engine = 1, body = 2, running_gear = 3 };

// What sort of vehicle a car.json describes ("kind": "car" | "bike"; missing = car, so the original cars and
// old saves read as before). Parts never cross kinds: a part belongs to one model (OwnedPart.car_id).
enum class VehicleKind { car = 0, bike = 1 };
VehicleKind vehicle_kind_from(const std::string& s);  // the type's built-in behavior (unknown: car)
const char* vehicle_kind_name(VehicleKind k);
// Save ids: shipped cars below 500 (the official ones below 200, the 2002-2010 cars 200-299), shipped bikes 500-599,
// the player's own vehicles 1000 and up.
// The original game's vehicles (converted from their .car files) are drawn mirrored left to right (the conversion
// negates one axis), so the part the 1999 data calls "Left" shows on the car's right. Their part names and their
// story jobs' texts swap Left and Right so the words match what the player sees. ids: the 13 cars and the sleigh.
bool mirrored_original(int car_id);
// Swaps the words Left and Right. names: every whole word; else only before a capitalized word ("Back Left Fender").
std::string swap_left_right(const std::string& s, bool names);
constexpr int kFirstBikeId = 500, kLastBikeId = 599;
inline bool shipped_bike_id(int id) { return id >= kFirstBikeId && id <= kLastBikeId; }
// Shipped minibikes (bike kind, ids 542-549) and dune buggies (car kind, 470-479, "enhanced"): the off-road line-up.
inline bool minibike_id(int id) { return id >= 542 && id <= 549; }
inline bool buggy_id(int id) { return id >= 470 && id <= 479; }
constexpr int kFirstNewCarId = 200, kLastNewCarId = 299;  // the shipped 2002-2010 cars (tools/carmodels/ship_cars.py)
inline bool shipped_new_car_id(int id) { return id >= kFirstNewCarId && id <= kLastNewCarId; }
constexpr int kFirstHolidayCarId = 400, kLastHolidayCarId = 419;  // the shipped holiday cars (tools/carmodels/ship_holiday.py)
inline bool holiday_car_id(int id) { return id >= kFirstHolidayCarId && id <= kLastHolidayCarId; }
constexpr int kFirstRigId = 750, kLastRigId = 899;  // shipped semis 750-799, campers 800-849, RVs 850-899 (ship_rigs.py)
constexpr int kFirstTractorId = 950, kLastTractorId = 999;  // shipped farm tractors (ship_tractors.py)
inline bool tractor_id(int id) { return id >= kFirstTractorId && id <= kLastTractorId; }
// Planting (March-May) and harvest (September-November): the farm busy seasons (month 1-12, PC clock).
inline bool farm_season(int month) { return (month >= 3 && month <= 5) || (month >= 9 && month <= 11); }
inline bool shipped_rig_id(int id) { return id >= kFirstRigId && id <= kLastRigId; }
constexpr float kBikeLean = 0.14f;
inline constexpr const char* kFrameNode = "$0Body";  // a made vehicle's fixed body (a bike's frame): not a part  // radians (about 8 degrees) a parked bike leans onto its kickstand

struct PartDef {
    int id = -1;                    // PD_ID; engine parts 0.., body 100.., running gear 1000..
    std::string name;               // PD_NAME
    bool custom = false;            // PD_CUSTOM: aftermarket part, not on a stock car
    Region region = Region::engine; // PD_REGION: which workshop tab
    std::string mesh;               // PD_MESHNAME: the model node it draws
    float cost_min = 0, cost_max = 0;
    std::vector<int> attach_dep;    // PD_ATTACHDEP: parts that must be fitted before this one
    std::vector<int> remove_dep;    // PD_REMOVEDEP: parts that must come off before this one
    uint64_t mutex = 0;             // PD_MUTEXCSET (64 bits; the original files use the low 32): parts sharing a bit can't be fitted together
    bool amea = false;              // PD_AMEA: an attach dependency also counts as met by a part sharing its mutex bits
    bool vic = false;               // PD_VIC
    int special = 0;                // PD_SPECIAL
    std::vector<std::array<float, 3>> bolts;  // PD_BOLT: one record per bolt, its position on the model
    // Enhanced parts kit (parts/cars/<car>/parts.json) only:
    bool kit = false;               // added by the kit, not in the official car.json
    std::vector<int> stands_for;    // fitted, this part also meets attach dependencies on these parts (a 4-barrel
                                    // carb carries the air filter like the stock carb it swaps with)
    std::string unlock;             // D1/G4: "unlock" key: kept out of the game until it is open (part_unlock_open)
    std::string about;              // Enhanced (C6): a line or two shown under its name in the hover box ("about")
    // Enhanced: an upgrade's own scores set in the Car Editor ("perf": {"hp" share of the factory hp, "handling",
    // "looks"}), used instead of the guess from its name.
    bool has_perf = false;
    float perf_hp = 0;
    // Enhanced (D3): how it turns in its Parts Bin slot ("bin_turn": [turn, tilt] in radians), set in the Car Editor.
    bool has_bin_turn = false;
    float bin_turn[2] = {0.7f, -0.35f};
    int perf_handling = 0, perf_looks = 0;
    // Enhanced StoreRoom (M2): spots it takes on the shelves, 1..3 ("store_size", Car Editor); 0 = worked out from
    // its name (storeroom::size_q).
    int store_size = 0;
    // Enhanced wheels and stance (src/stance.h). part.json / kit entries "sizes", "stance_step", "stripe", "lib".
    bool sizes = false;             // a tire that comes in Stock / Big / Huge and Normal / Wide (OwnedPart.size, .wide)
    std::string stance_step;        // a stance kit: "slammed", "lowered", "lifted", "biglift" ("" none)
    std::string stripe;             // a whitewall tire's stripe: "wide", "thin", "double", "redline", "goldline", "portawall"
    std::string lib;                // the library part it was fitted from ("" none): class kits move between vehicles
};

// Where a made vehicle's wheel sits (car.json "wheels", written by MAKE CAR): its node, center (car space) and
// radius. The lot's cinder blocks and the auction stage use them; vehicles without the list are guessed by node names.
struct WheelPoint {
    std::string node;
    std::array<float, 3> at{0, 0, 0};
    float radius = 0;
};

struct CarDef;
// On a mirror_sides car: swaps Left/Right in its part names (kit_only: just the kit's, the rest done already).
void swap_part_sides(CarDef& d, bool kit_only);
// Tests that compare a car against its raw kit data turn the swap off (ScopedNoSideSwap).
extern bool g_swap_sides;
struct ScopedNoSideSwap { bool was = g_swap_sides; ScopedNoSideSwap() { g_swap_sides = false; } ~ScopedNoSideSwap() { g_swap_sides = was; } };

struct CarDef {
    std::string folder;             // folder in the pack, e.g. "Mustang"
    std::string name;               // CD_NAME
    int id = -1;                    // CD_ID: the number saves use for this model
    bool mirror_sides = false;      // an original vehicle drawn mirrored: part names say the side the player sees
    int min_skill = 0;              // CD_MINSKILL: skill level needed before it shows up for sale
    VehicleKind kind = VehicleKind::car;  // Enhanced: the built-in behavior of its type (kinds.h)
    std::string kind_id = "car";          // Enhanced: "kind" in car.json (car, bike, or a type from data/kinds)
    bool enhanced = false;                // car.json "enhanced": a new car the Original game never had (Enhanced only)
    bool upright = false;  // "upright" in car.json: a three-wheeler (sidecar rig, trike) never leans on a kickstand
    std::string engine;             // Enhanced engine sound type (car.json "engine", e.g. "v8_modern"); "" = none set
    std::vector<PartDef> parts;     // in file order (the order the game shuffles from)
    std::vector<std::string> hidden_meshes;  // meshes of kit parts kept out (set_hidden_kit_parts): never drawn
    std::vector<std::string> roof;  // Enhanced: painted meshes the Roof two-tone repaints (car.json "roof"); empty: above the waist
    // Enhanced paint round 2 (M1-M4): car.json "paint_zones" {mesh: "roof"|"upper"|"lower"|"stripe"|"trim"|"wood"|"rim"|"glass"}
    // (paint styles, trim, rim and glass colors follow these; meshes not named are guessed by height and name),
    // "stripe_guide" {"centre_z", "body_line_y"} (car space: racing stripes run along centre_z, side stripes and
    // pinstripes along body_line_y) and "factory_colors" [paint chart indexes] (the model's factory colors).
    std::map<std::string, std::string> paint_zones;
    bool has_stripe_centre = false, has_body_line = false;
    float stripe_centre_z = 0, body_line_y = 0;
    std::vector<int> factory_colors;
    std::string zone_of(const std::string& mesh) const { auto it = paint_zones.find(mesh); return it == paint_zones.end() ? std::string() : it->second; }
    int hp = 0;                     // Enhanced: factory horsepower set in the Car Editor (car.json "hp"); 0 = worked out
    std::vector<std::string> interior;     // Enhanced: meshes inside (living area, cab) (car.json "interior"): the Workshop's INTERIOR tab
    bool is_interior(const std::string& node) const { return std::find(interior.begin(), interior.end(), node) != interior.end(); }
    int interior_color = -1;  // Enhanced (L3, M2): factory interior color, a paint chart index (car.json "interior_color"); -1 none
    std::vector<std::string> decal_spots;  // Enhanced (A7): meshes that take decals (car.json "decal_spots"); empty: the type's, else any
    std::vector<WheelPoint> wheels;  // Enhanced: made vehicles' wheels (car.json "wheels"); empty: guess by name
    // Enhanced wheels and stance (src/stance.h): biggest tire size without a lift (car.json "arch_room" 0 Stock,
    // 1 Big, 2 Huge; -1 = by its kind), the stance steps it allows ("stance"; empty = by class) and the meshes that
    // stay with the wheels when the body rises or drops ("with_wheel": axles, hubs, brakes; plus a name guess).
    int arch_room = -1;
    std::vector<std::string> stance_steps;
    std::vector<std::string> with_wheel;
    std::vector<NodeMove> moves;     // Enhanced (A5): parts that hinge or slide open (car.json "moves")
    std::vector<NodeMove> steers;    // C1: wheels that steer, as turns about the up axis (car.json "steers": node, pivot)
    // Enhanced (D2): where the Workshop camera starts ("start_view": [turn, height, distance in car sizes]).
    bool has_start_view = false;
    float start_view[3] = {0.6f, 0.3f, 2.6f};
    bool has_hitch = false;          // Enhanced (A4): car.json "hitch" {"at"}: where it tows from / is towed by
    float hitch[3] = {0, 0, 0};
    // Vehicle settings (C5, the player's own vehicles; Enhanced): car.json "year" (0 = not set), "often" (how often it
    // comes up in random jobs and auctions: 0 never, 1 rarely, 2 as any other, 3 often), "value" (the auction floor's
    // price times this, 0.5-2) and "tags" (C11: "truck", "muscle" put it in those sale days whatever its name).
    int year = 0;
    std::string cls;                 // car.json "class" (Enhanced customers fit it: family, work, muscle...; "" not set)
    int often = 2;
    float value = 1.0f;
    std::vector<std::string> tags;
    std::map<std::string, std::string> kit_skip;  // car.json "kit_skip": standard parts rows it doesn't need {label: why} (standard.h)
    std::vector<int> months;         // G3: car.json "months" (1-12) it comes up in by itself; empty: all year
    std::vector<std::string> owner_roles;  // G5: car.json "owner_roles", who especially brings it in (talk roles)
    std::string surprise_owner;      // G5: car.json "surprise_owner", an odd owner who comes now and then with a story
    std::string unlock;              // M6: car.json "unlock", a goal (styleunlock.h ids, an unlock key) before it comes up by itself; "secret": never
    std::string about;               // G2: car.json "about", what the vehicle is (Car Lot card, the Shop Manual)
    std::string owners;              // G3: car.json "owners", the owner's manual page text (the Shop Manual's Your Vehicles)
    const PartDef* part(int id) const;
};

// One line of cars/index.json: enough to list the cars without opening each one.
struct CarInfo {
    std::string folder, name;
    int id = -1, min_skill = 0;
    VehicleKind kind = VehicleKind::car;
    std::string kind_id = "car";
    int year = 0, often = 2;  // as CarDef (cars/index.json carries them for own vehicles)
    std::string cls;          // car.json "class" (Car Editor, Enhanced customers): family, work, muscle... ("" not set)
    std::vector<std::string> tags;
    bool enhanced = false;  // index "enhanced": a new car (the dune buggies) the Original game never had
    std::string unlock;  // as CarDef (cars/index.json carries it for own vehicles)
    std::vector<int> months;              // G3, as CarDef
    std::vector<std::string> owner_roles;  // G5, as CarDef
    std::string surprise_owner;            // G5, as CarDef
    std::string set;  // cars/index.json "set": a shipped set inside its type ("2000s"), with its own share (kinds.h)
};
std::vector<CarInfo> list_cars(const AssetPack& pack);
// Enhanced only: every type but car, and new cars flagged "enhanced" (Original mode hides them everywhere).
bool enhanced_only(const CarInfo& c);
// The off-road line-up: ATVs, side-by-sides, karts, minibikes and dune buggies (they can come in muddy).
bool offroad_vehicle(const CarInfo& c);
// Farm tractors (kind "tractor", ids 950-999).
bool tractor_vehicle(const CarInfo& c);
// A random job's or auction's vehicle (Enhanced): each type in the pool gets its share (kinds.h; bikes 1 in 4), however
// many of each are installed, cars what is left; a pool of one type: any. nullptr for an empty pool.
std::string kind_key(const CarInfo& c);  // its type id ("car", "bike", "atv"...), also for infos given only a kind
// Within a type, "often" weighs the pick (never / rarely / as any / often = 0 / 0.5 / 1 / 2; all "never": any).
const CarInfo* pick_vehicle(const std::vector<const CarInfo*>& pool, float kind_roll, float roll);
// The month (1-12, PC clock) pick_vehicle uses for types with a share by month (KindProfile::share_by_month);
// 0 = unknown (their plain share). The game sets it before it picks; tests set it as they need.
void set_pick_month(int month);
int pick_month();
// The settings' allowed values (C5): year 0 or 1900-2030, often 0-3, value 0.5-2 in steps of 0.1, tags known ones.
int clamp_often(int often);
float clamp_value(float value);
const std::vector<std::string>& vehicle_tags();  // "truck", "muscle"
const CarInfo* find_car(const std::vector<CarInfo>& cars, int id);
// One of the original game's own cars (Original mode offers only these): a shipped car (id under 1000) of the plain
// car type in no set. Bikes, other types, the 2002-2010 cars and the player's own vehicles are Enhanced only.
bool original_vehicle(const CarInfo& c);

// Reads cars/<folder>/car.json. Returns false and sets error on failure. With the parts kit switched on
// (set_parts_kit) and kit true, the car's kit (parts/cars/<folder>/parts.json in the pack) is merged in.
// Paint round 2 (D2): the official vehicles' factory colors (paint chart indexes, era-correct picks from the
// chart); empty for others. car.json "factory_colors" (Car Editor) wins.
std::vector<int> default_factory_colors(const std::string& folder);
bool load_cardef(const AssetPack& pack, const std::string& folder, CarDef& out, std::string& error, bool kit = true);

// Enhanced parts kit: new parts for the official cars kept beside them in the pack (parts/cars/<car>/:
// parts.json with part records in car.json form plus patches to official parts, parts.gltf with their meshes).
// Official car.json files stay untouched. Off by default; the game switches it with settings.updated().
void set_parts_kit(bool on);
bool parts_kit();
// Part ids the kits use (engine 60-99, body 160-199, running gear 1060-1099, tires and rims 1100-1139, class
// accessories 1200-1299; 1140-1199 kept for tire sizes; INTERIOR tab parts 2100-2199, body region); official
// cars stay below them.
constexpr int kInteriorKitLo = 2100, kInteriorKitHi = 2200;
bool kit_part_id(int id);
// Merges parts/cars/<folder>/parts.json into def (whatever set_parts_kit says). False if there is none or
// it can't be read; parts whose id the car already has are skipped.
bool apply_parts_kit(const AssetPack& pack, const std::string& folder, CarDef& def, std::string* error = nullptr);
// Shipped kit parts kept out of a car's catalog (secret parts not opened yet, naughty.h). Replaces the set.
void set_hidden_kit_parts(const std::string& folder, std::vector<int> ids);
// D1/G4: parts with an "unlock" key stay out of the game (Enhanced load_cardef with the kit) until this answers yes:
// (unlock key, vehicle folder, part name). Unset: every locked part stays out. The Car Editor still lists them.
void set_part_unlock_check(std::function<bool(const std::string&, const std::string&, const std::string&)> f);
bool part_unlock_open(const std::string& unlock, const std::string& folder, const std::string& part);
// True if def has parts from a kit.
bool has_kit(const CarDef& def);
// The same from car.json already read (the car editor keeps it and edits it).
bool cardef_from_json(const nlohmann::json& doc, const std::string& folder, CarDef& out, std::string& error);

}  // namespace gh
