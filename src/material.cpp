#include "material.h"

#include <algorithm>
#include <cctype>

#include "model.h"

namespace gh {

namespace {

const char* const kNames[kMaterialKinds] = {"plain", "paint", "chrome", "metal", "glass", "rubber", "plastic", "glow", "felt"};
const char* const kLabels[kMaterialKinds] = {"Plain", "Paint", "Chrome", "Bare Metal", "Glass", "Rubber", "Plastic", "Lamp Lens", "Felt"};

std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
bool has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }

}  // namespace

const char* material_name(Material m) {
    int i = int(m);
    return i >= 0 && i < kMaterialKinds ? kNames[i] : "auto";
}

const char* material_label(Material m) {
    int i = int(m);
    return i >= 0 && i < kMaterialKinds ? kLabels[i] : "Automatic";
}

bool material_from_name(const std::string& name, Material& out) {
    const std::string n = lower(name);
    for (int i = 0; i < kMaterialKinds; ++i)
        if (n == kNames[i]) { out = Material(i); return true; }
    static const std::pair<const char*, Material> syn[] = {
        {"mirror", Material::chrome}, {"window", Material::glass}, {"tire", Material::rubber}, {"tyre", Material::rubber},
        {"trim", Material::plastic}, {"lens", Material::glow}, {"bare metal", Material::metal}, {"lamp lens", Material::glow}};
    for (const auto& [s, m] : syn)
        if (n == s) { out = m; return true; }
    return false;
}

Material guess_material(const DrawPart& p) {
    if (p.paint) return Material::paint;
    if (p.glow) return Material::glow;
    if (p.rubber) return Material::rubber;
    const std::string mat = lower(p.material), node = lower(p.node);
    const bool textured = p.texture >= 0;
    const float r = p.color[0], g = p.color[1], b = p.color[2];
    const float mx = std::max({r, g, b}), mn = std::min({r, g, b});
    const float sat = mx > 0.001f ? (mx - mn) / mx : 0.0f;
    // names first: the original's "windows" / "tinted windows", the new cars' and kits' part names
    auto named = [&](const char* w) { return has(mat, w) || (!textured && has(node, w)); };
    // trim around and on the glass, and the dark rims and dividers of lamps: black plastic, not glass or lens
    if (has(mat, "wiper") || has(mat, "window frame") || has(mat, "window trim") || has(mat, "window seal") ||
        has(mat, "window surround") || has(mat, "lamp rim") || has(mat, "light rim") || has(mat, "divider") ||
        has(mat, "bezel rim") || has(mat, "seam") || has(mat, "louver"))
        return mx > 0.6f ? Material::chrome : Material::plastic;
    if (has(mat, "reflector ring")) return Material::chrome;
    if (named("glass") || named("window") || named("windshield") || named("windscreen") || has(mat, "tinted"))
        return Material::glass;
    // the original game's window color (pale cyan), wherever it is used without a texture
    if (!textured && std::abs(r - 0.588f) < 0.02f && std::abs(g - 0.863f) < 0.02f && std::abs(b - 0.863f) < 0.02f)
        return Material::glass;
    // rims and wheels (not the tire on them, not the steering wheel): by their style name
    const bool tread = has(mat, "tire") || has(mat, "tyre") || has(mat, "tread") || has(mat, "rubber");
    const bool acc = mat.rfind("$acc", 0) == 0 || mat.rfind("^acc", 0) == 0;
    const bool rim = !tread && !has(mat, "steering") && !has(node, "steering") && !(acc && has(mat, "sport_wheel")) &&
                     (has(mat, "rim") || (!textured && has(node, "rim")) || has(mat, "wheel") || has(mat, "spoke"));
    if (rim) {
        if (has(mat, "chrome") || has(mat, "wire") || has(mat, "polish") || has(mat, "spinner")) return Material::chrome;
        if (has(mat, "alloy") || has(mat, "mag") || has(mat, "sport") || has(mat, "forged") || has(mat, "billet") ||
            has(mat, "aluminum") || has(mat, "spoke"))
            return Material::metal;
        if (has(mat, "steel")) return Material::plain;  // painted steel wheels
    }
    if (named("rubber") || named("tire") || named("tyre") || has(mat, "tread") || has(mat, "hose") ||
        (has(mat, "wire") && !has(mat, "rim")))
        return Material::rubber;
    if (named("lens") || named("headlight") || named("taillight") || named("tail light") || named("head light") ||
        named("fog light") || named("turn signal") || named("lamp") || named("marker light") || named("beacon") ||
        named("reflector") || named("light bar") || named("light_bar") || named("rock_light") || named("ditch_light") ||
        named("signal") || (textured && has(mat, "light") && !has(mat, "light bar") && !has(mat, "lightweight"))) {
        if (!(named("housing") || named("foot") || named("mount") || named("bracket") || named("bar frame"))) {
            // the dark and gray untextured pieces of a lamp are its body, not its lens
            if (!textured && mx < 0.14f) return Material::plastic;
            if (!textured && acc && sat < 0.2f && mx < 0.7f) return Material::metal;
            return Material::glow;
        }
    }
    if (named("chrome") || named("polished")) return Material::chrome;
    if (has(mat, "gauge ring") && mx > 0.6f) return Material::chrome;
    // soft and small things that are never metal, however pale: fabric, dice, fresheners, figures, wood, plastic
    static const char* const kSoft[] = {"seat", "dash", "carpet", "headliner", "door card", "doorcard", "door panels", "custom door", "arm rest",
        "gauge", "console", "dice", "air freshener", "pine tree", "hula", "bobblehead", "floor mat", "seat cover",
        "subwoofer", "speaker", "tent", "kayak", "hood bra", "cushion", "upholster", "fabric", "leather", "vinyl",
        "plastic", "wood", "canvas", "radio", "head unit", "decal", "sticker", "pillow", "mattress", "blanket", "curtain",
        "cushion", "bedding", "towel", "rug"};
    for (const char* w : kSoft)
        if (named(w)) return Material::plain;
    // wheels: the dark plain part is the tire, the pictured part the rim
    if (has(node, "wheel") && !has(node, "steering") && !(acc && has(mat, "sport_wheel"))) {
        if (!textured && mx < 0.3f) return Material::rubber;
        if (textured) return Material::metal;
    }
    if (named("exhaust") || named("muffler") || named("header") || named("pipe") || named("rotor") || named("caliper"))
        return Material::metal;
    if (!textured && sat < 0.08f) {  // gray parts by how bright they are
        if (mx > 0.78f) {  // pale gray: chrome only where chrome is usual, cast and bare metal elsewhere
            static const char* const kShiny[] = {"bumper", "grille", "grill", "trim", "mirror", "handle", "bezel", "emblem",
                "badge", "hubcap", "hub cap", "molding", "moulding", "strip", "nerf", "step", "bull bar", "hitch",
                "horn", "valve cover", "air cleaner", "stack", "tip", "spinner", "ornament", "chain",
                "shell", "fender", "door", "skin"};  // the last: a bare polished body (an Airstream)
            static const char* const kDull[] = {"heater", "furnace", "propane", "fridge", "screen", "latch", "access"};
            for (const char* w : kDull)
                if (named(w)) return Material::metal;
            for (const char* w : kShiny)
                if (named(w)) return Material::chrome;
            return Material::metal;
        }
        if (mx > 0.42f) return Material::metal;
        if (mx < 0.14f) return Material::plastic;
    }
    return Material::plain;
}

Material part_material(const DrawPart& p) {
    if (p.material_tag >= 0 && p.material_tag < kMaterialKinds) return Material(p.material_tag);
    return guess_material(p);
}

}  // namespace gh
