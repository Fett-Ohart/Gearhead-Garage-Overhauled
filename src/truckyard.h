// Enhanced Truck Yard (Fett approved the UI page's 13a "busy yard", Dec 13): where rigs and semi trailers park,
// apart from the car lot. Elevated view over a working yard: two rows of stalls nose-in to a center lane, the
// player's bays painted gold and numbered in row A, other haulers' rigs and trailers parked as scenery (some for
// sale), a fuel canopy and office at the far end, fence, light poles with string lights, a tree line and props.
// Built in code like the junkyard (outdoor_build.h). The UI thread draws the tag, badges and Your Rigs strip
// over it; this file owns the 3D layout, stall places and camera moves.
#pragma once

#include <string>
#include <vector>

#include "camera.h"
#include "math3d.h"
#include "model.h"

namespace gh {
struct Mechanic;
struct OwnedCar;
}  // namespace gh

namespace gh::truckyard {

// Your rigs and loose trailers in bay order (bay k = index k), at most m.truck_bays of them: own yard vehicles not
// in the Workshop, not parked in a shop bay and not out hauling. A trailer rides behind its rig (and takes no bay)
// when that rig is in the yard too. free_bays = the bays left over.
std::vector<OwnedCar*> bay_cars(Mechanic& m);
int free_bays(Mechanic& m);

inline constexpr float kGround = -12.0f;
inline constexpr float kPitch = 330.0f;     // z between stalls
inline constexpr int kStalls = 10;          // stalls per row
inline constexpr float kNoseA = 330.0f;     // row A noses point +x and stop at this x
inline constexpr float kNoseB = 1200.0f;    // row B noses point -x and stop at this x
inline constexpr float kLaneX = 765.0f;     // the center lane
inline constexpr int kStartBays = 4, kMaxBays = 10, kBayStep = 2;  // player bays: 4 at start, +2 up to 10

float stall_z(int k);
// Where a vehicle in a stall stands: model front at -x (as every lot model), its box mn..mx, resting at y = rest.
// Row 0 (A) faces +x, row 1 (B) faces -x; the front bumper stops at the row's nose line.
Mat4 stall_place(int row, int k, Vec3 mn, Vec3 mx, float rest);
// A trailer parked behind its tractor (towed): the trailer's front sits gap units behind the tractor's back.
Mat4 behind_place(int row, int k, float tractor_len, Vec3 mn, Vec3 mx, float rest, float gap = 10);

// The yard's dressing (node groups "truckyard:*"): bays = the player's gold numbered bays (kStartBays..kMaxBays);
// sold = stalls (stall_id) whose used rig you bought, so they stand empty with no FOR SALE board.
// holiday (holidaydeco, Holiday Events Full): canopy bulbs, office door, sign topper, flags, the far fence...
Model make_dressing(int bays, const std::vector<int>& sold = {}, const std::string& holiday = "");

// A plain 53 ft dry van (scenery until the semis thread's trailer models ship): white box about 1000 long, 156
// wide, roof at 252, on two rear axles and landing legs; front at -x, ground at y = 0. stripe: 0 none, 1..5 a
// colored band along the sides.
Model make_van(int stripe);
// Scenery: what stands in a stall that is not the player's. kind: 0 empty, 1 rig, 2 tractor alone, 3 trailer
// alone. for_sale: a FOR SALE board in the windshield (a used rig to buy). Same layout each career (seeded by
// stall), so the yard looks lived in, not shuffled each visit.
struct Scenery { int kind = 0; bool for_sale = false; int paint = 0; int van = 0; };
Scenery scenery_at(int row, int k, int bays, const std::vector<int>& sold = {});
inline int stall_id(int row, int k) { return row * kStalls + k; }
// Used rigs for sale: a bought one's stall stays empty this long (days), then another hauler parks there.
inline constexpr int kRestockDays = 7;
// What a used rig costs: its worth (parts value) less a little, to the nearest $100.
float used_price(float worth);

// Camera moves. overview: the establishing view over the whole yard (pulls back when all 10 bays are built);
// bay: glide down to a player bay; walk: the side view along a parked rig.
Camera overview(int bays);
Camera bay_view(int bay);
Camera walk_view(int bay, float rig_len);
// Moves cam a share t (0..1) of the way to want (target, yaw, pitch, distance), for glides between views.
Camera glide(const Camera& from, const Camera& want, float t);

}  // namespace gh::truckyard
