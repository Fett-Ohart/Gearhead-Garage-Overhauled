// Tires made from a short description (Enhanced, tire builder B1): a tread, a rubber color and colored rings on the
// sidewall. The game uses it for its own tire types (autoparts.h: mud tires, the whitewall styles); the Model Creator's
// tire mode builds the same description and saves it with a library part ("tire": {...}), so players make their
// own whitewalls, red-lines and knobbly tires that grow with tire sizes like the game's.
//
//   {"tread": "smooth" | "street" | "mud" | "bar" | "rib" | "turf" | "pull" | "spade" | "winter", "rubber": [r, g, b], "rings": [{"from": 0.80, "to": 0.845, "color": [r, g, b]}]}
//
// Ring radii are shares of the tire's outer radius (the rim edge is at about 0.6). Raised letters are not made yet.
#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "math3d.h"
#include "model.h"

namespace gh {

// bar: farm rear tire, chevron bar lugs; rib: farm front, three raised ribs; turf: lawn tire, shallow blocks;
// pull: cut pulling tire, tall straight bars; spade: a steel wheel with spade lugs (no rubber look: color it steel);
// winter: a snow tire, small siped blocks in four staggered rows and chunky shoulder blocks.
enum class TireTread { smooth, street, mud, bar, rib, turf, pull, spade, winter };
constexpr int kTireTreads = 9;
const char* tire_tread_name(TireTread t);  // "Smooth", "Street", "Mud", "Bar Lug", "Ribbed", "Turf", "Pulling", "Steel Spade", "Winter"

struct TireRing {
    float from = 0.8f, to = 0.845f;  // radius shares
    float color[4] = {0.93f, 0.92f, 0.88f, 1};
};

struct TireSpec {
    TireTread tread = TireTread::street;
    float rubber[4] = {0.075f, 0.075f, 0.08f, 1};
    std::vector<TireRing> rings;
};

// One flat-colored piece of a made tire (the rubber, each ring).
struct TirePiece {
    std::vector<Vertex> verts;
    float color[4] = {1, 1, 1, 1};
    bool rubber = false;
    void tri(Vec3 a, Vec3 b, Vec3 c);
    void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d) { tri(a, b, c); tri(a, c, d); }
};

// A tire around the axis z through c: outer radius r, width w, its outer face toward side (+1 or -1, the car's
// right or left). Car space (64 units = 1 m).
std::vector<TirePiece> make_tire(const TireSpec& spec, Vec3 c, float r, float w, float side);

// The named whitewall styles: "wide", "thin", "double", "redline", "goldline", "portawall" (rings added to base).
TireSpec stripe_spec(const std::string& stripe, TireSpec base = {});
const std::vector<std::string>& stripe_styles();

// JSON (the library part's "tire"); false with error when it is not a tire description.
bool tire_spec_from_json(const nlohmann::json& j, TireSpec& out, std::string& error);
nlohmann::json tire_spec_to_json(const TireSpec& t);

}  // namespace gh
