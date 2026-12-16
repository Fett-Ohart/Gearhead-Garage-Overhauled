// Parts every vehicle of a class gets by itself (Enhanced), with no kit file: Fett's rule that no vehicle goes in
// without every sensible part. Added while the parts kit is on (load_cardef), meshes made from the vehicle's own
// wheel spots (car.json "wheels", else the kit's mounts.json wheel_* spots), so new vehicles get them for free.
//
//   Stance kits (src/stance.h), ids 1140-1144: <Class> Slam Kit / Lowering Kit / Rake Kit / Lift Kit / Big Lift Kit.
//   One shared mutex bit (one stance at a time). Which steps a vehicle takes: car.json "stance", else by its class.
//   The same id on every vehicle, so a class kit off one car goes on any other of its class (K2).
//   More tire types, ids 1150-1195 (1150 + 10 * position + type): Mud (trucks, off-road), Thin Whitewall, Red-Line,
//   Double Whitewall, Gold-Line, Port-a-Wall. Cloned from the kit's whitewall at each wheel (same rules, sizes),
//   meshes made at load to the size of that whitewall.
//   Camper whitewall wheels with chrome dog-dish caps, ids 1194-1197.
//   Bike whitewalls, ids 1190-1193: cruisers, tourers and scooters without whitewalls get "<Pos> Whitewall Tire".
//   Winter (Fett 2026-12-14): "Winter Tire" at each kit wheel (type 9: road cars, trucks, vans, SUVs), semis' drive
//   wheels and RVs' wheels as "<Pos> Winter Wheel(s)" (same ids: they have no kit tires), and a "Block Heater" (1198)
//   in the side of the engine block of cars, trucks, semis, RVs and tractors, its cord run to the front.
#pragma once

#include <string>
#include <vector>

#include "assets.h"
#include "cardef.h"
#include "model.h"

namespace gh {

constexpr int kStanceKitId0 = 1140;  // + index in kStanceSteps
constexpr int kTyreTypeId0 = 1150;   // + 10 * position (fl fr bl br) + type: mud, thin, red-line, double, gold, port-a-wall,
                                     // 6-8 big rims, 9 winter (on rigs and RVs: their wheel parts, see below)
constexpr int kWinterTyreK = 9;
constexpr int kBikeWhitewallId0 = 1190;  // + the bike's stock tire (front, rear...): W2 bike whitewalls
constexpr int kCamperWhitewallId0 = 1194;  // + the camper's stock wheel part (left, right): W3 camper whitewalls
constexpr int kBlockHeaterId = 1198;  // winter: "Block Heater" on cars, trucks, semis, RVs and tractors
constexpr int kAutoIdFirst = 1140, kAutoIdLast = 1199;
inline bool auto_part_id(int id) { return id >= kAutoIdFirst && id <= kAutoIdLast; }

// "Truck", "Muscle Car", ... from car.json class / tags ("" = takes no stance kits: bikes, rigs, campers, race cars).
std::string stance_class_label(const CarDef& def, const AssetPack* pack = nullptr);
// The steps it takes: car.json "stance", else by class.
std::vector<std::string> stance_steps_for(const CarDef& def, const AssetPack* pack = nullptr);

struct WheelSpot { Vec3 pos; float radius = 0, width = 0; };
// The vehicle's wheel spots without its model: car.json "wheels", else parts/cars/<car>/mounts.json wheel_*.
std::vector<WheelSpot> wheel_spots(const AssetPack& pack, const CarDef& def);

// The engine block a block heater goes in (a stock engine part named "... Block"), or null; and whether the vehicle's
// type takes one (not race cars, bikes, karts or ATVs).
const PartDef* engine_block(const CarDef& def);
// the heater sits where nothing on the Engine tab hides it (not behind the headers): tests
bool block_heater_in_view(const AssetPack& pack, const CarDef& def);
bool block_heater_kind(const CarDef& def, const AssetPack* pack = nullptr);
// Adds the records (load_cardef calls it when the kit is on). Also renames the older truck "Lift Kit" (shocks and
// blocks that never raised anything) to "Lift Shocks" so it can't be mixed up with the real kits.
void add_auto_parts(const AssetPack& pack, CarDef& def);
// K2: the part id a class kit, tire or rim off one vehicle has on another (the Parts Bin or Storeroom moving it), or
// -1 when it doesn't fit there: stance kits go to any vehicle of the same class, tires and rims to the same wheel.
int moved_part_id(const CarDef& from, int id, const CarDef& to);
// Adds their meshes to the vehicle's model (hidden unless fitted, like any aftermarket part).
void add_auto_meshes(const AssetPack& pack, const CarDef& def, Model& model);

}  // namespace gh
