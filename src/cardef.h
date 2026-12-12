// A car's definition from its .car file (autodata.cpp in the original): its parts and how they fit.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "assets.h"

namespace gh {

enum class Region { engine = 1, body = 2, running_gear = 3 };

// What sort of vehicle a car.json describes ("kind": "car" | "bike"; missing = car, so the original cars and
// old saves read as before). Parts never cross kinds: a part belongs to one model (OwnedPart.car_id).
enum class VehicleKind { car = 0, bike = 1 };
VehicleKind vehicle_kind_from(const std::string& s);
const char* vehicle_kind_name(VehicleKind k);
// Save ids: shipped cars below 500, shipped bikes 500-599, the player's own vehicles 1000 and up.
constexpr int kFirstBikeId = 500, kLastBikeId = 599;
inline bool shipped_bike_id(int id) { return id >= kFirstBikeId && id <= kLastBikeId; }
constexpr float kBikeLean = 0.14f;  // radians (about 8 degrees) a parked bike leans onto its kickstand

struct PartDef {
    int id = -1;                    // PD_ID; engine parts 0.., body 100.., running gear 1000..
    std::string name;               // PD_NAME
    bool custom = false;            // PD_CUSTOM: aftermarket part, not on a stock car
    Region region = Region::engine; // PD_REGION: which workshop tab
    std::string mesh;               // PD_MESHNAME: the model node it draws
    float cost_min = 0, cost_max = 0;
    std::vector<int> attach_dep;    // PD_ATTACHDEP: parts that must be fitted before this one
    std::vector<int> remove_dep;    // PD_REMOVEDEP: parts that must come off before this one
    uint32_t mutex = 0;             // PD_MUTEXCSET: parts sharing a bit can't be fitted together
    bool amea = false;              // PD_AMEA: an attach dependency also counts as met by a part sharing its mutex bits
    bool vic = false;               // PD_VIC
    int special = 0;                // PD_SPECIAL
    std::vector<std::array<float, 3>> bolts;  // PD_BOLT: one record per bolt, its position on the model
};

struct CarDef {
    std::string folder;             // folder in the pack, e.g. "Mustang"
    std::string name;               // CD_NAME
    int id = -1;                    // CD_ID: the number saves use for this model
    int min_skill = 0;              // CD_MINSKILL: skill level needed before it shows up for sale
    VehicleKind kind = VehicleKind::car;  // Enhanced: "kind" in car.json
    std::vector<PartDef> parts;     // in file order (the order the game shuffles from)
    const PartDef* part(int id) const;
};

// One line of cars/index.json: enough to list the cars without opening each one.
struct CarInfo {
    std::string folder, name;
    int id = -1, min_skill = 0;
    VehicleKind kind = VehicleKind::car;
};
std::vector<CarInfo> list_cars(const AssetPack& pack);
const CarInfo* find_car(const std::vector<CarInfo>& cars, int id);

// Reads cars/<folder>/car.json. Returns false and sets error on failure.
bool load_cardef(const AssetPack& pack, const std::string& folder, CarDef& out, std::string& error);
// The same from car.json already read (the car editor keeps it and edits it).
bool cardef_from_json(const nlohmann::json& doc, const std::string& folder, CarDef& out, std::string& error);

}  // namespace gh
