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
        default: return "";
    }
}

}  // namespace gh
