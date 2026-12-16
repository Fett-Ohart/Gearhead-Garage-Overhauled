// Enhanced car lot and auction (the "Car Lot" and "Auction" settings rows, Updated): what the outdoor
// scenes add around the original's — soft shadows under the cars, light that follows the game clock,
// lamp light at night. Classic and Original draw the scenes exactly as before.
#pragma once
#include <algorithm>
#include "math3d.h"
#include "render3d.h"

namespace gh {

// A soft shadow on the ground under a car whose model spans mn..mx (model space), placed by `place`.
// turn: the car's turn about the up axis (radians), for a car on the auction turntable.
void add_car_shadow(Renderer3D::Env& env, Vec3 mn, Vec3 mx, const Mat4& place, float turn = 0);

}  // namespace gh

#include <string>
#include <array>
#include <vector>

#include "cardef.h"
#include "scene.h"
#include "holidaydeco.h"

namespace gh {

// Car lot dressing (Enhanced, Updated): chain-link fence along the open side, lamp heads on the lot's poles
// and three more lamp posts by the fence, painted slot numbers, an attendant booth and the garage building
// at the end of the row (its sign painted with the mechanic's name). Built for the original's carlot scene.
// Nodes: "lot:<group>:<thing>", groups garage, fence, booth, lamps, numbers.
// month 1..12 adds the season: fallen leaves in October and November, snow banked along the fence and wall
// from December to February (0 = none).
// row2: spaces bought in the second row (L9); a carport goes over the first three and the last three of them.
// holiday: a holidaydeco id ("" = none): the lot's string lights take the holiday's colors and its props go on
// lot_holiday_spots() (nodes "lot:holiday:<thing>").
// Shop growth U8/U12/K2: the shop's earned looks on the lot. sign: "classic" (cream and red), "neon", "gas" (an old
// gas station front: white board, red and blue trim) or "gold" (Owner mode: green and gold). pump, clock, tow: the
// earned lot decorations (a vintage gas pump and a neon clock by the garage, an old tow truck by its side wall).
struct LotLooks {
    std::string sign = "classic";
    std::string patch;  // U9: the shop patch (keepsakes.h) at both ends of the roadside sign, "" none
    bool pump = false, clock = false, tow = false;
};
Model make_lot_dressing(const Scene& lot, const std::string& mechanic, int month = 0, int row2 = 0,
                        const std::string& holiday = "", const LotLooks& looks = {});
std::vector<holidaydeco::Spot> lot_holiday_spots();
// The bigger lot (L9, Updated): spaces bought with cash make a second row across the lane from the first, the cars
// facing them. Second-row space j (0..11) is across from first-row space 12-j, so walking along the lot goes
// down one row and back up the other. Spaces come in blocks of four.
constexpr int kLotRow2Spaces = 12, kLotSpaceBlock = 4;
constexpr float kLotRow2X = -330;
// Where second-row space j's car stands (x, slot height, z), from the scene's first-row slots.
Vec3 lot_row2_centre(const Scene& lot, int j);
// The price of the next block of four when `bought` are already bought; 0 when the row is full.
int lot_space_price(int bought);
// The carports over the lot: the first row's three booth-end spaces, and with the second row its first and last
// three. xl: the edge over the lane, xb: the back edge.
struct LotCarport { float xl, xb, z0, z1; };
std::vector<LotCarport> lot_carports(const Scene& lot, int row2);
// Their roofs as shade on the ground: under a roof the asphalt stays clear of snow and rain (render3d shadows with a
// negative strength).
// skip: carports left out (bit k = lot_carports()[k]), as lot_carport_blocked gives.
void add_lot_roof_shade(Renderer3D::Env& env, const Scene& lot, int row2, int skip = 0);
// Carports a tall vehicle stands under (semis, RVs: taller than the roof's beams): bit k = lot_carports()[k]. Those are
// left out of the lot (node groups carport, carport2, carport3) so nothing pokes through a roof. Vehicles: their world
// bounding boxes (min, max).
int lot_carport_blocked(const Scene& lot, int row2, const std::vector<std::pair<Vec3, Vec3>>& vehicles);
constexpr float kCarportClearance = 220;  // from the asphalt up to the underside of the beams
// Fields round the lot out to the far-off tree line (make_lot_dressing's "lot:far" band), drawn as ground so car
// shadows, snow and rain fall on them like the lot: the scene has no ground past the fence or the ends of the row.
Model make_lot_surroundings(const Scene& lot);
// Painted lines and numbers (13..) of the bought second-row spaces, drawn as ground (car shadows fall on it).
Model make_lot_row2_paint(const Scene& lot, int row2);
// Where the lamps' light comes from (lamp heads), for the night light.
std::vector<Renderer3D::Env::Lamp> lot_lamps(const Scene& lot);
// Groups to leave out for a camera at eye (it is inside or right behind them).
void lot_dressing_hidden(const Model& dressing, Vec3 eye, std::vector<std::string>& out);

}  // namespace gh

namespace gh {

// Auction stage dressing (Enhanced, Updated). The car stands on a round turntable whose front edge stays on
// the original stage; the stage is extended backwards with the same planks, with an AUCTION banner on two
// poles carrying spotlights behind it, the auctioneer's podium and gavel on the left and a LOT placard on the
// right. center: the car's center at stage height (world); radius: the turntable's. plank: the stage's own
// texture (nullptr: plain wood color). Nodes "stage:<thing>".
// Prop spots (B17, Model Creator props): where a player's prop stands, its ground point (world) and which way its
// front (+x) faces (radians about y). Lot: 8 spots behind parking spaces 1-8, toward the fence (modeler.h
// kLotPropSpots); stage: 4 spots beside and behind the turntable, facing the crowd (kStagePropSpots).
Vec3 lot_prop_spot(int i, float& facing, bool row2 = false);  // row2: behind the second row, by the fence
Vec3 stage_prop_spot(int i, Vec3 center, float radius, float& facing);
Vec3 hall_prop_spot(int i, Vec3 center, float radius, float& facing);  // C2: round the hall floor, beside the crowd
Model make_stage_dressing(Vec3 center, float radius, float car_height, int lot_number, const Image* plank,
                          const std::string& banner = "AUCTION", const std::string& holiday = "");  // holiday: holidaydeco
Model make_turntable(float radius, float height, const Image* plank);  // centered on 0, standing on y = 0
// The sell pile's Parts Lot on the auction turntable: a wooden crate heaped with parts. Centered on 0, standing on y = 0.
Model make_parts_crate(const Image* plank, int parts);
constexpr float kTurntableHeight = 7;
constexpr float kStageFrontZ = -137;  // the original stage's front edge (scenes/auction floor)
// Where the turntable's center goes so its front stays on the stage: z of the car's center, moved back if needed.
inline float stage_centre_z(float car_z, float radius) { return std::min(car_z, kStageFrontZ - 4 - radius); }
// The auctioneer's calls chalked on the board by the LOT placard: 0 none, 1 going once, 2 going twice, 3 sold,
// 4 no sale. The nodes to leave out of the stage dressing for a call.
inline constexpr const char* kStageCalls[4] = {"once", "twice", "sold", "nosale"};
std::vector<std::string> stage_hidden_calls(int call);
// The floor in front of the stage: bidders (the first `bidders` spots, each with a numbered paddle) and the
// rest who came to watch, seated on folding chairs. A spot: where the chair stands, the way the figure faces
// (yaw 0 = toward -z) and its size (1 = full grown). Nodes "bidder:<n>:...".
struct BidderSpot { Vec3 base; float yaw = 0, scale = 0.75f; };
Model make_bidders(const std::vector<BidderSpot>& spots, int bidders, uint32_t seed);
// The auction crowd sits in the director's chairs painted under the stage view (gfx/Gfx24/auction.png), backs to
// us: one figure per chair, drawn side by side kCrowdCell apart and laid over each chair so only what is above the
// chair back shows. Chair backs in 640x480 screen units: left edge, top edge, width.
struct CrowdChair { float x, top, width; };
inline constexpr std::array<CrowdChair, 4> kAuctionChairs = {{
    {102, 290, 70}, {365, 290, 67},   // back row
    {46, 344, 94}, {404, 344, 94},    // front row, drawn last (in front)
}};
inline constexpr float kCrowdCell = 120;      // figure units between figures in the row
inline constexpr float kCrowdBottom = 78;     // the row picture covers figure heights kCrowdBottom..+kCrowdHeight
inline constexpr float kCrowdHeight = 122;    // (a raised paddle reaches about 195)
inline constexpr float kCrowdPitch = 0.12f;   // seen from a little above, like the painted chairs
inline constexpr float kChairBackTop = 85;    // figure height the chair back reaches
inline constexpr float kChairBackUnits = 58;  // chair back width in figure units (shoulders are 38)
// Enhanced auction hall: the painted dirt floor and chairs under the stage view are covered by a concrete floor
// picture and 3D director's chairs, drawn like the crowd (one chair per cell, kCrowdCell apart, scaled into each
// chair's rect). The first four are kAuctionChairs (the crowd sits in them); the rest stand empty at the edges.
// Drawn in this order (back rows first).
inline constexpr std::array<CrowdChair, 8> kHallChairs = {{
    {102, 290, 70}, {365, 290, 67}, {46, 344, 94}, {404, 344, 94},
    {-40, 290, 70}, {470, 290, 70}, {-43, 441, 115}, {470, 441, 115},
}};
inline constexpr int kHallChairOrder[8] = {4, 0, 1, 5, 2, 3, 6, 7};
inline constexpr float kHallChairTop = 92;     // the chair picture covers figure heights 0..kHallChairTop
inline constexpr float kHallFloorTop = 331;    // the hall floor picture covers screen y kHallFloorTop..470
inline constexpr float kHallFloorX0 = 12, kHallFloorX1 = 513;
Model make_hall_chairs(int n);
// The hall floor under the chairs, seen from the seats: concrete, saw-cut joints and yellow aisle lines running
// to the stage, soft shadows under each chair. Covers screen x kHallFloorX0..X1, y kHallFloorTop..470, at `px`
// pixels per screen unit.
Image hall_floor_image(int px);
// The nodes to leave out so that bidder n (raised[n-1]) has the paddle up or the arm in the lap.
std::vector<std::string> bidders_hidden(int bidders, const std::vector<bool>& raised);

}  // namespace gh

namespace gh {

// Cars on the Enhanced lot and auction stage look like their state: a car with a wheel off stands on a stack
// of cinder blocks there (in the car's own model space, drawn with the car's transform). Empty model when
// every wheel is on. hidden: the car's nodes not drawn (parts not fitted).
// ground: the height in the car's own space that stands on the ground (rest_height).
// wheels: the vehicle's wheel points (car.json "wheels") when it has them; otherwise wheels are found by node name.
Model make_cinder_blocks(const Model& car, const std::vector<std::string>& hidden, float ground,
                         const std::vector<WheelPoint>* wheels = nullptr);
// The height in the car's own space that stands on the ground: the lowest of what shows, and of the stock wheels
// even when they are off (it then stands on cinder blocks at its own height). The whole model's bottom would count
// upgrades that are not fitted, like a Bronco's big tires, and leave the car floating. aftermarket: their meshes.
float rest_height(const Model& car, const std::vector<std::string>& hidden, const std::vector<std::string>& aftermarket);
// A FOR SALE (or SOLD) A-frame sign standing off the front corner of a car in the lot, in the car's model space.
Model make_sale_sign(const Model& car, bool sold);
// A For Sale car on the Enhanced lot: a price card on the dash behind the windshield and on the shelf behind
// the back window (each only when that glass is on the car). Empty model when the car has neither.
Model make_window_cards(const Model& car, const CarDef& def, const std::vector<std::string>& hidden, int price);
// The asking price painted on the cards: the car's worth rounded to $50, at least $50.
int asking_price(float worth);
// How dusty a car looks on the Updated lot after sitting there `parked` paid jobs: none for the first 3, then
// thicker up to 0.5 after about 13.
inline float lot_dust(int parked) { return std::clamp(float(parked - 3) / 20.0f, 0.0f, 0.5f); }

}  // namespace gh

namespace gh {

// Outdoor light for the Enhanced lot and stage, from the player's own clock: morning, day, an orange sunset,
// night with the lamps lit, blending smoothly between them. hour: 0..24 local time.
struct OutdoorLight {
    float sun[3] = {1, 1, 1};  // light color over the 3D
    float sky[3] = {1, 1, 1};  // multiplies the clouds picture
    float lamps = 0;           // lamp light strength
    float stars = 0;           // stars in the sky, 0..1
    float gray = 0;            // overcast: how far the clouds picture goes to flat gray, 0..1
};
OutdoorLight outdoor_light(float hour);
// Weather days on the Updated lot (L7, looks only): about one day in five is overcast, and wet with puddles unless
// there is snow on the ground. Picked from the calendar date, so a day keeps its weather.
bool weather_day(int year, int month, int day);
OutdoorLight overcast(const OutdoorLight& l);  // the same hour under a gray sky: flatter, cooler, dimmer
float season_snow(int month);  // snow on the lot's ground for a month 1..12 (0 none .. 1)
// The clouds picture tinted for the light, with a few stars when it is dark.
Image tint_sky(const Image& clouds, const OutdoorLight& light);

}  // namespace gh
