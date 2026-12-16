// Enhanced StoreRoom walk-in (round 2 V3/V5): the room you step into from the stock sheet. Yellow steel racks along
// the walls, one more set with each shelving step (storeroom.h kSteps), low shelves at the bottom of each rack for big
// parts, tire stacks on the floor by the door (T2), a work light and the shop's stencil sign. Built in code like the
// Workshop bay and the JunkYard (outdoor_build.h). Parts are drawn from their own car models (main.cpp), each set on
// a spot from store_layout; this file only says where the spots are and which part goes where.
#pragma once

#include <array>
#include <string>
#include <vector>

#include "math3d.h"
#include "model.h"

namespace gh {

// One place on a shelf (or on the floor). at = the middle of the shelf surface under it; w across, d deep, h clear
// height above it. low: a bottom shelf (big parts); tire: a floor stack by the door; bay: which rack set (0 based);
// row: the shelf from the bottom (0 = low); facing: the yaw the camera looks from to see it (toward the room).
struct ShelfSpot {
    Vec3 at;
    float w = 50, d = 40, h = 40;
    bool low = false, tire = false;
    int bay = 0, row = 0;
    float facing = 0;
};

struct StoreLayout {
    int level = 1;            // storeroom level 1..5 (0 = not bought: drawn as level 1)
    int bays = 1;             // rack sets (8 spots each)
    float width = 360, depth = 300, height = 280;  // the room: x -width/2..width/2, z 0 (door wall)..depth, y 0..height
    std::vector<ShelfSpot> spots;  // every upper and low shelf spot, then the tire stacks
    // The floor plan (S2): per rack set its middle in plan cells (kPlanCell units, x across the room, z from the
    // door) and its turn 0..3 (0 faces the door, 1 faces +x, 2 faces the back wall, 3 faces -x).
    std::vector<std::array<int, 3>> racks;
};

inline constexpr float kRackBay = 100.0f;    // a rack set's width
inline constexpr float kRackDepth = 44.0f;
inline constexpr int kTireStack = 4;         // tires to a floor stack
inline constexpr float kPlanCell = 5.0f;     // the floor plan's snap (5 units)

// The room for a level with the player's racks (Mechanic::store_racks): saved racks that still fit stay where they
// are, racks added by a shelving step go to their usual place (or the first free one).
StoreLayout store_layout(int level, const std::vector<std::array<int, 3>>& racks = {});
// The usual places (along the back wall, then down the sides) and the fitting described above.
std::vector<std::array<int, 3>> store_default_racks(const StoreLayout& lay);
std::vector<std::array<int, 3>> store_fit_racks(const StoreLayout& lay, const std::vector<std::array<int, 3>>& saved);
// Rack i stands inside the walls, clear of the doorway, the tire stacks and the other racks.
bool store_rack_ok(const StoreLayout& lay, const std::vector<std::array<int, 3>>& racks, size_t i);
// Where the tire stacks stand (by the door; more from the loft step).
std::vector<Vec3> tire_stacks(const StoreLayout& lay);
// The room's model (node groups "store:*").
Model make_store_room(const StoreLayout& lay);

// What goes where: per stored part (in Mechanic::store order) its quarter-spot size and whether it is a tire or rim.
// Returns a spot index per part; tires share a stack spot (kTireStack each); -1 = no spot left (drawn nowhere; the
// shelf space rules keep that from happening). stack: each tire's place in its stack (0 = bottom), else 0.
std::vector<int> store_assign(const StoreLayout& lay, const std::vector<int>& size_q, const std::vector<bool>& tire,
                              std::vector<int>* stack = nullptr);

// A big part's place: both low spots of its rack set (s and s + 1) as one.
ShelfSpot store_big_spot(const StoreLayout& lay, int s);

// Where the camera stands to look at a spot (target, yaw, pitch, distance), inside the room.
void store_view(const StoreLayout& lay, const ShelfSpot& s, Vec3& target, float& yaw, float& pitch, float& distance);
// The room seen from the door when the shelves are empty.
void store_overview(const StoreLayout& lay, Vec3& target, float& yaw, float& pitch, float& distance);

// Fits a part (model-space box lo..hi) onto a spot: the matrix that stands it there (flat panels on edge, too big
// parts shrunk to fit, never grown). stack: a tire's place in its floor stack.
Mat4 store_part_place(const ShelfSpot& s, Vec3 lo, Vec3 hi, int stack = 0);

}  // namespace gh
