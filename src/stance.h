// Wheels and stance (Enhanced): how high a vehicle sits and how big its tyres are, drawn without changing its model.
//
// A stance kit (a part with "stance_step") lifts or drops the body: slammed, lowered, rake (nose down, tail up),
// lifted, biglift. A tyre that "sizes" comes as Stock / Big / Huge and Normal / Wide (OwnedPart.size, .wide): its
// mesh grows outward from the bead (the rim stays the same), a wide one sticks out further, and the axle and body rise
// by what the tyre grew so it still stands on the ground. Nothing in the model files changes: stance_draw works out a
// matrix per mesh node (the renderer's node_xf, also used for picking and bolts) and a tyre deform per tyre node.
//
// Steps are big enough to see at a glance from the normal workshop and lot views, never silly (Fett, 2026-12-13).
// Units are car units (64 = 1 m).
#pragma once

#include <array>
#include <map>
#include <string>
#include <vector>

#include "cardef.h"
#include "math3d.h"
#include "mechanic.h"
#include "model.h"

namespace gh {

// Steps, low to high. "rake" sits between lowered and stock (nose down, tail up).
constexpr const char* kStanceSteps[] = {"slammed", "lowered", "rake", "lifted", "biglift"};
bool stance_step_known(const std::string& step);
const char* stance_step_label(const std::string& step);  // "Slammed", "Lowered", "Rake", "Lifted", "Big Lift"
// Body rise at the front and back axle for a step (negative = lower).
void stance_step_rise(const std::string& step, float& front, float& back);
// Tyre sizes: outer radius factor for 0 Stock, 1 Big, 2 Huge; width factor of a Wide tyre (and its rim).
float tyre_size_scale(int size);
constexpr float kWideTyre = 1.6f, kWideRim = 1.45f;  // wider outward from the inner face, like a deep-dish set
const char* tyre_size_label(int size);  // "Stock", "Big", "Huge"
std::string tyre_label(int size, bool wide);  // the name prefix: "", "Big", "Huge Wide", "Wide"

// What the fitted parts do: the stance step and each sized tyre's node.
struct StanceLook {
    std::string step;                         // "" stock
    struct Tyre { int size = 0; bool wide = false; };
    std::map<std::string, Tyre> tyres;        // by mesh node: every fitted tyre that sizes (Stock ones too)
    bool any() const { return !step.empty() || !tyres.empty(); }
};
StanceLook stance_of(const CarDef& def, const std::vector<OwnedPart>& fitted);

// A tyre deform for the renderer: centre (car space), bead radius, outward factor k (radius r > bead becomes
// bead + (r - bead) * k), width factor along the axle (z) and the z it widens from (the inner face). The same 8
// floats go to the vertex shader: cx, cy, cz, bead, k, width, on, inner z.
using TyreDeform = std::array<float, 8>;

struct StanceDraw {
    std::map<std::string, Mat4> node_xf;      // every node that moves (body, wheels, things that stay with them)
    std::map<std::string, TyreDeform> deform; // tyre nodes that grow or widen
    float top_rise = 0;                       // how much higher the top of the vehicle is (carport, camera)
    bool any = false;
};
// Works it out for one vehicle model. Wheel spots come from def.wheels, else from wheel-like node names.
void stance_draw(const Model& model, const CarDef& def, const StanceLook& look, StanceDraw& out);

// A point on a part (bolts) where it is drawn: through the node's matrix, if it moves.
Vec3 stance_point(const StanceDraw& d, const std::string& node, Vec3 p);

// Fit rule (R4): Huge tyres need a lift (lifted / biglift) unless the vehicle's arches take them; slammed takes only
// Stock tyres. Returns "" when it fits, else the reason shown on the part card.
std::string tyre_fit_problem(const CarDef& def, const std::string& step, int size);
int arch_room_of(const CarDef& def);  // car.json "arch_room", else by kind (trucks and off-road 1, others 0)

// The stance kit or sized tyres a part list carries, for prices: a size costs more (Big x1.35, Huge x1.8, Wide x1.25).
float tyre_price_factor(int size, bool wide);

}  // namespace gh
