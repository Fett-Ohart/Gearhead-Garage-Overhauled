#include "painttaste.h"

#include <algorithm>

#include "mechanic.h"

namespace gh {

std::vector<PaintTaste> paint_tastes(const OwnedCar& c, const std::vector<int>& factory) {
    std::vector<PaintTaste> out;
    const std::string& s = c.style;
    if (s == "Flames" || s == "Scallops" || s == "Pinstripe") out.push_back(PaintTaste::hot_rodder);
    if (std::find(factory.begin(), factory.end(), c.paint) != factory.end() && c.finish == 0 && c.worn == 0 && s.empty() && !c.look.any())
        out.push_back(PaintTaste::collector);
    if (c.finish == 5 || c.finish == 6 || c.finish == 11 || c.finish == 12) out.push_back(PaintTaste::kid);
    if (s.find("Camo") != std::string::npos || c.finish == 3) out.push_back(PaintTaste::off_roader);
    if (c.look.rim_special == 4 || c.look.glow >= 0 || c.finish == 8) out.push_back(PaintTaste::lowrider);
    // the wheels and stance (the ids are the same on every vehicle: autoparts.h, tools/parts/wheels.py)
    bool high = false, low = false, white = false;
    int huge = 0;
    for (const auto& p : c.parts) {
        if (p.id == 1143 || p.id == 1144) high = true;
        if (p.id == 1140 || p.id == 1141) low = true;
        if (p.id >= 1150 && p.id < 1190 && (p.id - 1150) % 10 == 0) high = high || p.size >= 1;  // Big mud tires
        if (p.id >= 1100 && p.id < 1140 && (p.id - 1100) % 10 == 5) white = true;  // the kit's whitewall
        if (p.id >= 1150 && p.id < 1190 && (p.id - 1150) % 10 >= 1 && (p.id - 1150) % 10 <= 5) white = true;
        if (p.id >= 1190 && p.id < 1194) white = true;
        huge += p.size >= 2;
    }
    if (high || huge >= 4) out.push_back(PaintTaste::lift_fan);
    if (low) out.push_back(PaintTaste::low_fan);
    if (white) out.push_back(PaintTaste::whitewall_fan);
    return out;
}

PaintTaste roll_paint_taste(const OwnedCar& c, const std::vector<int>& factory, float roll) {
    const auto t = paint_tastes(c, factory);
    if (t.empty() || roll >= 0.5f) return PaintTaste::none;
    return t[std::min(t.size() - 1, size_t(roll / 0.5f * float(t.size())))];
}

float paint_taste_factor(PaintTaste t) {
    switch (t) {
        case PaintTaste::hot_rodder: return 1.12f;
        case PaintTaste::collector: return 1.10f;
        case PaintTaste::kid: return 1.15f;
        case PaintTaste::off_roader: return 1.08f;
        case PaintTaste::lowrider: return 1.12f;
        case PaintTaste::lift_fan: return 1.10f;
        case PaintTaste::low_fan: return 1.10f;
        case PaintTaste::whitewall_fan: return 1.08f;
        default: return 1.0f;
    }
}

const char* paint_taste_line(PaintTaste t) {
    switch (t) {
        case PaintTaste::hot_rodder: return "Love the flames and stripes!";
        case PaintTaste::collector: return "Factory colour, nothing added. Nice.";
        case PaintTaste::kid: return "That paint changes as you walk by!";
        case PaintTaste::off_roader: return "That paint is ready for the trails.";
        case PaintTaste::lowrider: return "Chrome and glow. What a cruiser.";
        case PaintTaste::lift_fan: return "Look at the height on it! Those tires!";
        case PaintTaste::low_fan: return "Now that sits right. Nice and low.";
        case PaintTaste::whitewall_fan: return "Whitewalls! Just like my dad's car.";
        default: return "";
    }
}

}  // namespace gh
