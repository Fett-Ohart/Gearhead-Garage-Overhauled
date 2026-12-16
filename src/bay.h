// Workshop bay (Enhanced): a small low-poly garage room drawn around the car in the Workshop instead of
// the original's plain gray, built from code like the car lot's props: concrete floor with a soft shadow
// under the car, block walls, a roll-up door, a workbench with a pegboard, a tool chest, a tire stack, an
// oil drum and two shop lights. Calm mid-grays so Show Condition colors and small parts stay easy to see.
// Walls the camera has moved past are left out (with the props on them), so the car is never hidden.
#pragma once
#include <algorithm>
#include <string>
#include <vector>

#include "model.h"

namespace gh {

// Builds the room around a car whose model spans car_min..car_max, standing on floor_y.
// Node names: "bay:<wall>:<thing>" where <wall> is floor, ceiling, front (-x), back (+x), left (-z), right (+z).
// photos (Enhanced customer photo wall): faces of customers whose jobs are done, newest first; up to kBayPhotos go on a
// cork board on the back wall as pinned instant photos ("bay:back:photos", "bay:back:cork").
inline constexpr size_t kBayPhotos = 12;
// The dyno bay (Enhanced, dyno.h): the same room painted as a dyno cell, the car's driven wheels on a pair of steel
// rollers in a floor pit (hazard edges), straps to floor anchors, a big cooling fan at the nose, a console cart with the
// monitor (screen) and a printer, and on the back wall a board of the shop's best sheets. No workbench, chest or photos.
struct DynoBay {
    float drive_x = 0;            // center of the driven wheels (x) and their radius
    float wheel_r = 20;
    float track_z0 = 0, track_z1 = 0;  // outer faces of the driven wheels
    Image screen;                 // the console monitor (dyno_screen_picture)
    std::vector<Image> pull_sheets;  // D4 pull night: the best tractor pulls, a green-headed row under the board
    std::vector<Image> sheets;    // the wall of best pulls (dyno_sheet_picture), best first, kDynoWall at most
    // Farm tractors (D1): tested through the PTO shaft, not on rollers: an absorber unit behind the tractor with a
    // driveshaft to the PTO stub, and no roller pit.
    bool pto = false;
};
// Where the rollers go for a car: its driven wheels ('^' wheel nodes; the rear pair, +x). False with no wheels.
bool dyno_bay_wheels(const Model& car, const std::vector<std::string>& hidden, DynoBay& out);
// How dark the soft shadow painted into the floor under the car is (0..1; 0.45 normally). Look 3 draws a real
// shadow, so it keeps only a faint contact shade there.
void set_bay_painted_shadow(float depth);
// Trophies on the workbench (Enhanced): kTrophyPedalTractor = the pedal tractor for finishing Farmer Earl's line (L4).
inline constexpr unsigned kTrophyPedalTractor = 1;
void set_bay_trophies(unsigned flags);
// The roll-up door in the front wall (ahead of the car, at -x): its wall's x, bottom and top, and width.
struct BayDoor { float x = 0, bottom = 0, top = 0, width = 0; };
BayDoor bay_door(Vec3 car_min, Vec3 car_max, float floor_y);
// holiday: a holidaydeco id ("" = none) dresses the room for it (nodes "bay:<wall>:holiday:<thing>").
// calendar: the wall calendar page (holidaydeco::calendar_image) hung on the right wall near the door ("bay:right:calendar").
// Shop looks bought on the Shop Plans sheet (shop growth E7/W4): things that dress the bay, looks only.
struct BayLooks {
    bool radio = false, coffee = false, fridge = false, posters = false, floor_paint = false, lights = false, trophies = false;
    bool gold_chest = false;  // K2: an Owner-mode career on this computer: the tool chest in gold
    bool vintage_chest = false;  // U6: Old Hank's chest (Hank's Pick), machinist green with brass handles
    struct Keepsake { int kind = 0; float r = 0, g = 0, b = 0; };  // U7: keepsakes.h Kind (frame, plaque, cup, rosette, poster)
    std::vector<Keepsake> keepsakes;  // on a shelf on the right wall, door side of the bench
    int certificate = -1, cert_step = 0;  // R4: the rank certificate on the left wall (ranks.h tier, step), -1 none
    bool store_door = false;  // StoreRoom L3: a door in the left wall, between the tool chest and the tires, to the shed
    bool any() const { return radio || coffee || fridge || posters || floor_paint || lights || trophies || certificate >= 1 || store_door || !keepsakes.empty() || vintage_chest; }
};
Model make_bay(Vec3 car_min, Vec3 car_max, float floor_y, const std::vector<Image>& photos = {}, const DynoBay* dyno = nullptr,
               const std::string& holiday = "", const Image* calendar = nullptr, const BayLooks& looks = {});
// Where the player's props (Model Creator, place "workshop", D2) stand in the bay: two along the side walls near
// the door, two against the back wall either side of the cork board, clear of the bench, chest, tires and drum.
// facing turns the prop's front (+x) into the room. wall: the bay wall it stands by ("left", "right", "back"),
// so it is left out with that wall when the camera moves past it.
inline constexpr int kBayPropSpots = 4;
Vec3 bay_prop_spot(int i, Vec3 car_min, Vec3 car_max, float floor_y, float& facing, const char*& wall);
// A customer's face as an instant photo: white card, the picture in the square, a wider margin below.
Image instant_photo(const Image& face);

// The bay's nodes to leave out for a camera at eye: every wall (and its props) the eye is outside of,
// and the ceiling when the eye is above it.
void bay_hidden(const Model& bay, Vec3 eye, std::vector<std::string>& out);

// Where the floor goes for a car: the lowest point of its fitted wheels or skis ('^' nodes named *wheel*,
// *whl*, *ski*, *tire*, *tire*). With none fitted, the bottom of the smallest set of wheels (so the stock wheels touch the
// floor once they go back on), else the lowest point drawn. visible(node) says whether a node is drawn now.
template <class Visible>
float bay_floor(const Model& car, Visible visible, float fallback) {
    float fitted = 1e30f, smallest = -1e30f, any = 1e30f;
    for (const auto& p : car.parts) {
        if (p.photo_model) continue;
        std::string n;
        for (char c : p.node) n += char(c >= 'A' && c <= 'Z' ? c + 32 : c);
        const bool wheel = !n.empty() && n[0] == '^' &&
                           (n.find("wheel") != std::string::npos || n.find("whl") != std::string::npos ||
                            n.find("ski") != std::string::npos || n.find("tire") != std::string::npos || n.find("tyre") != std::string::npos ||
                            n.find("tire") != std::string::npos) &&  // bike tires are their own parts
                           n.find("spare") == std::string::npos;     // a spare on a carrier is not what it stands on
        const bool shown = visible(p.node);
        // open_state also marks aftermarket parts that only draw when fitted (upgrade wheels): a fitted
        // upgrade wheel is what the car stands on; real opened panels are never wheels.
        if (p.open_state && !(wheel && shown)) continue;
        if (!wheel && !shown) continue;
        float lo = 1e30f;
        for (uint32_t i = p.first; i < p.first + p.count && i < car.vertices.size(); ++i)
            lo = std::min(lo, car.vertices[i].pos[1]);
        if (lo > 1e29f) continue;
        if (wheel && shown) fitted = std::min(fitted, lo);
        if (wheel) smallest = std::max(smallest, lo);
        if (shown) any = std::min(any, lo);
    }
    if (fitted < 1e29f) return fitted;
    if (smallest > -1e29f) return smallest;
    return any < 1e29f ? any : fallback;
}

}  // namespace gh
