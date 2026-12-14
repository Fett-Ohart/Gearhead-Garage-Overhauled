// Enhanced paint round 2, part 4: colour beyond the painted body. Rim colours (C1), body-colour filler strips (C2),
// blackout trim (C3), window tint (C4), engine bay colours (C5) and underglow (C6), worked out part by part from
// what each part of the model is (a rim, glass, a plain grey strip, bright trim, an engine dress-up part), or from
// the car.json "paint_zones" tags ("rim", "trim", "glass") where a model has them.
#pragma once

#include <array>
#include <string>
#include <vector>

#include "model.h"
#include "paint.h"

namespace gh {

struct CarDef;
struct Mechanic;

enum class LookClass { other, rim, glass, strip, trim, bay };
LookClass look_class(const DrawPart& p, const CarDef* def);

// The car's extra looks (OwnedCar.look, saved as "look"). Colours are paint chart indexes, -1 = stock.
struct CarLook {
    int rim = -1;          // rim colour (chart index)
    int rim_special = 0;   // 0 none, 1 gold, 2 black, 3 bronze, 4 chrome (wins over rim)
    bool strips = false;   // the grey filler strips in the body colour
    bool blackout = false; // strips and bright trim in satin black, dark rims
    int tint = 0;          // 0 none, 1 light, 2 medium, 3 dark
    int bay = -1;          // engine dress-up parts colour (chart index)
    bool bay_chrome = false;
    int glow = -1;         // underglow colour (chart index), -1 off
    int stripe = -1;       // whitewall stripe colour (chart index), -1 white (W4: wide, thin, double, port-a-wall)
    bool any() const { return rim >= 0 || rim_special || strips || blackout || tint || bay >= 0 || bay_chrome || glow >= 0 || stripe >= 0; }
    bool operator==(const CarLook&) const = default;
};

// How the renderer shows one part: mode 0 its own look, 1 colour times its texture, 2 flat colour; finish as
// Renderer3D::Item::finish (0 = none).
struct PartLook {
    float color[4] = {1, 1, 1, 1};
    int mode = 0;
    int finish = 0;
};

// One PartLook per model part (same order as model.parts); empty when the look is all stock.
std::vector<PartLook> build_part_looks(const Model& m, const CarDef* def, const CarLook& look, const Rgb& body,
                                       const std::vector<Rgb>& chart);

// Underglow (C6): a 1x1 glowing pad on the ground (x and z -0.5..0.5, y 0), bright in the middle and fading to
// black at the edge; drawn under a car on the lot at night, scaled to the car and coloured by a PartLook (mode 1).
Model underglow_model();

// Unlocks: rim colours, strips and tint open; gold rims from Expert; blackout from Handy; engine bay colours from
// Expert; underglow is secret (the Graveyard Shift badge and a Glow car painted). Sandbox: all open.
enum class LookOption { rim_color, rim_gold, rim_black, rim_bronze, rim_chrome, strips, blackout, tint, bay, bay_chrome, underglow };
bool look_open(const Mechanic& m, LookOption o);

}  // namespace gh
