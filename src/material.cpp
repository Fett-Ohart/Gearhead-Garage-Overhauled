#include "material.h"

#include <algorithm>
#include <cctype>

#include "model.h"

namespace gh {

namespace {

const char* const kNames[kMaterialCount] = {"plain", "paint", "chrome", "metal", "glass", "rubber", "plastic", "glow"};
const char* const kLabels[kMaterialCount] = {"Plain", "Paint", "Chrome", "Bare Metal", "Glass", "Rubber", "Plastic", "Lamp Lens"};

std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
bool has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }

}  // namespace

const char* material_name(Material m) {
    int i = int(m);
    return i >= 0 && i < kMaterialCount ? kNames[i] : "auto";
}

const char* material_label(Material m) {
    int i = int(m);
    return i >= 0 && i < kMaterialCount ? kLabels[i] : "Automatic";
}

bool material_from_name(const std::string& name, Material& out) {
    const std::string n = lower(name);
    for (int i = 0; i < kMaterialCount; ++i)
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
    if (named("glass") || named("window") || named("windshield") || named("windscreen") || has(mat, "tinted"))
        return Material::glass;
    // the original game's window colour (pale cyan), wherever it is used without a texture
    if (!textured && std::abs(r - 0.588f) < 0.02f && std::abs(g - 0.863f) < 0.02f && std::abs(b - 0.863f) < 0.02f)
        return Material::glass;
    if (named("rubber") || named("tire") || named("tyre") || has(mat, "hose") || has(mat, "wire")) return Material::rubber;
    if (named("lens") || named("headlight") || named("taillight") || named("tail light") || named("head light") ||
        named("fog light") || named("turn signal") || named("lamp"))
        return Material::glow;
    if (named("chrome")) return Material::chrome;
    // wheels: the dark plain part is the tyre, the pictured part the rim
    if (has(node, "wheel")) {
        if (!textured && mx < 0.3f) return Material::rubber;
        if (textured) return Material::metal;
    }
    if (named("exhaust") || named("muffler") || named("header") || named("pipe") || named("rotor") || named("caliper"))
        return Material::metal;
    if (named("seat") || named("dash") || named("carpet") || named("headliner") || named("door card") || named("doorcard") ||
        named("gauge") || named("console"))
        return Material::plain;
    if (!textured && sat < 0.08f) {  // grey parts by how bright they are
        if (mx > 0.78f) return Material::chrome;
        if (mx > 0.42f) return Material::metal;
        if (mx < 0.14f) return Material::plastic;
    }
    return Material::plain;
}

Material part_material(const DrawPart& p) {
    if (p.material_tag >= 0 && p.material_tag < kMaterialCount) return Material(p.material_tag);
    return guess_material(p);
}

}  // namespace gh
