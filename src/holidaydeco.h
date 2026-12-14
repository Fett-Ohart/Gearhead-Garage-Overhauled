// Holiday dressing for every place (Enhanced): one prop kit shared by the car lot, the Truck Yard, the JunkYard, the
// auction hall and the Workshop rooms, for all 11 holidays of talk::When::holiday(). A scene marks its spots (the
// fence line, a door, its sign, lamp posts, a patch of ground, an inside wall...) and add() puts the holiday's props
// on them: painted plywood cutouts on stakes, jack-o'-lanterns, hay bales, a lit tree, balloons, flags on posts...
// Built from code in the outdoor props' calm low-poly style. Glowing bits (bulbs, lantern faces) are glow pieces,
// never lamps (the lot already uses all 8). No bunting (turned down for the lot). Settings, Holiday Events: only
// "Full" dresses the places (talk::holiday_mode()).
// Units: the scenes' own, about 100 to a meter. Nodes: "<place>:holiday:<thing>".
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "model.h"
#include "outdoor_build.h"

namespace gh::holidaydeco {

enum class SpotKind {
    fence,        // along a fence or rail: pos = a point on its foot line, facing = out toward the viewer, width = run length
    door,         // a door: pos = bottom middle of the doorway's face, width = door width (wreath, flowers, a heart...)
    sign,         // the top middle of a sign board: a topper on it, or a small board hung below
    post,         // the foot of a lamp post or pole: a flag, a wreath or a pumpkin at its foot
    ground,       // a patch of grass or asphalt: pos = middle, width = room across (hay bales, a tree, eggs...)
    wall_in,      // an inside wall: pos = a point on the wall at eye height, facing = into the room (cutouts, garland)
    window,       // the bottom middle of a window: a cutout or heart lights on the sill
    roof_edge,    // a roof's front edge: pos = middle, width = length (a string of bulbs)
    stack,        // the top of a tire stack or a crushed-car stack (a pumpkin, a wreath, a star)
    canopy_edge,  // the front edge of a canopy (the Truck Yard fuel canopy): bulbs or a garland of cutouts
    crane,        // the tip of a crane boom: a star, a big heart, or a string of bulbs hanging down
    table,        // a bench or table top: small things (a mini tree, a pumpkin, a vase of flowers)
    banner,       // where the holiday's words board hangs: pos = top middle of the board, width = room across
    bunting,      // a run of pennants in the holiday's colors: pos = middle of the line at hang height, width = its length
                  // (keep runs off the lines a place's light strings already hang on, so they never double up)
};

struct Spot {
    SpotKind kind = SpotKind::ground;
    Vec3 pos;
    Vec3 facing{0, 0, -1};   // horizontal, toward where the camera usually is
    float width = 100;
    float scale = 1;         // props bigger for places seen from far off (the car lot)
};

// The 11 holidays, in the UI icon atlas's order.
const std::vector<std::string>& holidays();

// Today's holiday if the places should be dressed for it: When::now().holiday() when Holiday Events is Full, else "".
// GH_HOLIDAY=<id> forces one (tests, Manual shots), GH_HOLIDAY=none forces none.
std::string today();

// Adds the holiday's props on the spots to b. Textures it needs are appended to tex (the builder's texture indices
// follow tex). seed: the same seed gives the same layout. Returns how many props were placed.
int add(outdoor::Builder& b, std::vector<Image>& tex, const std::string& place, const std::string& holiday,
        const std::vector<Spot>& spots, uint32_t seed = 1);

// Colors for light strings a place already has (fence bulbs, a sign's bulbs), 4 repeating; for no holiday the
// usual warm white. Glow strength is left to the caller.
std::array<Vec3, 4> bulb_colors(const std::string& holiday);

// The day of the month a holiday falls on ("" for an ordinary day): Groundhog Feb 2, Valentine's Feb 14, St. Patrick's
// Mar 17, Easter (computed), Mother's Day (2nd Sunday of May), Father's Day (3rd Sunday of June), July 4, Halloween
// Oct 31, Thanksgiving (4th Thursday of November), Christmas Dec 25, New Year's Jan 1.
std::string holiday_on(int year, int month, int day);
// The shop's wall calendar page (B1) for a month, today ringed in red marker; holidays_on marks the holidays (cells
// in the holiday's color, the month's holiday cutout as the picture). 256 x 336.
Image calendar_image(int year, int month, int day, bool holidays_on);

// The painted plywood cutout pictures (transparent around the shape), for tests and the picture sheet.
Image cutout_image(const std::string& name);
const std::vector<std::string>& cutout_names();

}  // namespace gh::holidaydeco
