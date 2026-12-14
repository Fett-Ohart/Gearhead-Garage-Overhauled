#include "carlook.h"

#include <map>

#include <algorithm>
#include <cctype>
#include <cmath>

#include "achievements.h"
#include "cardef.h"
#include "mechanic.h"

namespace gh {

namespace {
bool near3(const float* c, float r, float g, float b, float tol) {
    return std::fabs(c[0] - r) < tol && std::fabs(c[1] - g) < tol && std::fabs(c[2] - b) < tol;
}
bool has(const std::string& s, const char* sub) { return s.find(sub) != std::string::npos; }
std::string lower(std::string s) {
    for (char& ch : s) ch = char(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}
}  // namespace

LookClass look_class(const DrawPart& p, const CarDef* def) {
    if (p.paint || p.photo_model || p.glow) return LookClass::other;
    if (def) {  // the editors' tags first
        const std::string z = def->zone_of(p.node);
        if (z == "rim") return p.rubber ? LookClass::other : LookClass::rim;
        if (z == "glass") return LookClass::glass;
        if (z == "trim") return LookClass::trim;
    }
    const std::string n = lower(p.node);
    if (has(n, "wheel") || has(n, "rim")) return p.rubber ? LookClass::other : LookClass::rim;
    const bool body = !n.empty() && n[0] == '$';
    if (near3(p.color, 0.59f, 0.86f, 0.86f, 0.03f)) return LookClass::glass;  // the original's window colour
    if (body && p.texture < 0 && near3(p.color, 0, 0, 0, 0.01f)) return LookClass::glass;  // tinted windows
    if (body && p.texture < 0) {
        const float r = p.color[0], g = p.color[1], b = p.color[2];
        const bool grey = std::fabs(r - g) < 0.04f && std::fabs(g - b) < 0.05f;
        if (grey && r >= 0.55f && r <= 0.78f) return LookClass::strip;   // cowl, valance and trunk-edge fillers
        if (grey && r > 0.78f && !has(n, "hose") && !has(n, "nit")) return LookClass::trim;  // bright trim
    }
    if (!n.empty() && n[0] == '#' && (has(n, "block") || has(n, "filter") || has(n, "valve") || has(n, "cover") ||
                                      has(n, "aircl") || has(n, "intake") || has(n, "head")))
        return LookClass::bay;
    return LookClass::other;
}

bool interior_dyed(const std::string& node, const CarDef* def) {
    if (!def || !def->is_interior(node)) return false;
    for (const auto& d : def->parts) {
        if (d.mesh != node) continue;
        std::string n = d.name;
        for (auto& ch : n) ch = char(std::tolower(static_cast<unsigned char>(ch)));
        for (const char* no : {"plush", "suede", "custom", "cover", "racing", "bucket", "mat", "sheepskin", "harness", "air-ride"})
            if (n.find(no) != std::string::npos) return false;
        return d.region == Region::body && (n.find("carpet") != std::string::npos || n.find("headliner") != std::string::npos ||
                                            n.find("door panel") != std::string::npos || n.find("seat") != std::string::npos);
    }
    return false;
}

int light_dash(Model& m, const CarDef& def) {
    if (def.interior.empty()) return 0;
    std::map<std::string, bool> lit;
    for (const auto& d : def.parts) {
        if (!def.is_interior(d.mesh)) continue;
        std::string n = d.name;
        for (auto& ch : n) ch = char(std::tolower(static_cast<unsigned char>(ch)));
        if (n.find("gauge") != std::string::npos || n.find("stereo") != std::string::npos || n.find("sound bar") != std::string::npos)
            lit[d.mesh] = true;
    }
    int n = 0;
    for (auto& p : m.parts)
        if (lit.count(p.node) && !p.glow) { p.glow = true; ++n; }
    return n;
}

Rgb interior_wear(int condition) {
    // faded, sun-bleached cloth with a brown cast of dirt: a little at 1, a lot at 0
    if (condition >= 2) return {1, 1, 1};
    if (condition == 1) return {0.80f, 0.74f, 0.64f};
    return {0.60f, 0.52f, 0.40f};
}

std::vector<PartLook> build_part_looks(const Model& m, const CarDef* def, const CarLook& look, const Rgb& body,
                                       const std::vector<Rgb>& chart, const std::map<std::string, int>* worn) {
    std::vector<PartLook> out;
    const int inside = look.inside >= 0 ? look.inside : def ? def->interior_color : -1;
    bool any_worn = false;
    if (worn && def)
        for (const auto& [node, c] : *worn)
            if (c < 2 && def->is_interior(node)) any_worn = true;
    if (!look.any() && inside < 0 && !any_worn) return out;
    out.resize(m.parts.size());
    auto chart_rgb = [&](int i) -> Rgb { return chart.empty() ? Rgb{1, 1, 1} : chart[size_t(std::max(0, i)) % chart.size()]; };
    auto set = [](PartLook& pl, const Rgb& c, int mode, int finish) {
        pl.color[0] = c[0]; pl.color[1] = c[1]; pl.color[2] = c[2]; pl.color[3] = 1;
        pl.mode = mode; pl.finish = finish;
    };
    std::map<std::string, const PartDef*> striped;  // W4: whitewall tyres whose white takes the stripe colour
    if (look.stripe >= 0 && def)
        for (const auto& d : def->parts)
            if (d.stripe == "wide" || d.stripe == "thin" || d.stripe == "double" || d.stripe == "portawall") striped[d.mesh] = &d;
    for (size_t k = 0; k < m.parts.size(); ++k) {
        const DrawPart& p = m.parts[k];
        PartLook& pl = out[k];
        if (!striped.empty() && striped.count(p.node)) {
            if (p.texture >= 0) set(pl, chart_rgb(look.stripe), 1, 0);  // the kit's painted whitewall: black stays black
            else if (p.color[0] > 0.6f) set(pl, chart_rgb(look.stripe), 2, 0);  // a stripe ring (the rubber is dark)
            continue;
        }
        if (inside >= 0 && interior_dyed(p.node, def)) {
            // the stock inside pictures are dark cloth and vinyl (about 0.2) and a light headliner (about 0.7): the color
            // is scaled so the dyed part comes out near the chart color, the weave still showing
            const Rgb c = chart_rgb(inside);
            const bool light = p.node.find("headliner") != std::string::npos || p.node.find("Headliner") != std::string::npos;
            if (p.texture >= 0) {
                const float k = light ? 1.35f : 4.2f;
                set(pl, {c[0] * k, c[1] * k, c[2] * k}, 1, 0);
            } else {
                const float l = std::clamp((p.color[0] + p.color[1] + p.color[2]) / 3.0f / 0.2f, 0.6f, 1.5f);
                set(pl, {std::min(1.0f, c[0] * l), std::min(1.0f, c[1] * l), std::min(1.0f, c[2] * l)}, 2, 0);
            }
            continue;
        }
        switch (look_class(p, def)) {
            case LookClass::rim: {
                const int mode = p.texture >= 0 ? 1 : 2;  // textured rims keep their spokes, tinted
                switch (look.rim_special) {
                    case 1: set(pl, {0.95f, 0.74f, 0.30f}, mode, 1); break;   // gold, metallic
                    case 2: set(pl, {0.13f, 0.13f, 0.14f}, mode, 7); break;   // black, satin
                    case 3: set(pl, {0.62f, 0.43f, 0.26f}, mode, 1); break;   // bronze, metallic
                    case 4: set(pl, {0.92f, 0.92f, 0.95f}, mode, 8); break;   // chrome
                    default:
                        if (look.rim >= 0) set(pl, chart_rgb(look.rim), mode, 0);
                        else if (look.blackout) set(pl, {0.30f, 0.30f, 0.32f}, mode, 7);  // darkened with the trim
                }
                break;
            }
            case LookClass::strip:
                if (look.blackout) set(pl, {0.08f, 0.08f, 0.09f}, 2, 7);
                else if (look.strips) set(pl, body, 2, 0);
                break;
            case LookClass::trim:
                if (look.blackout) set(pl, {0.08f, 0.08f, 0.09f}, p.texture >= 0 ? 1 : 2, 7);
                break;
            case LookClass::glass:
                if (look.tint > 0) {
                    static const float kShade[4] = {1, 0.62f, 0.38f, 0.16f};
                    const float s = kShade[std::clamp(look.tint, 0, 3)];
                    if (p.color[0] + p.color[1] + p.color[2] > 0.05f)
                        set(pl, {p.color[0] * s, p.color[1] * s * 0.97f, p.color[2] * s}, 2, 0);
                }
                break;
            case LookClass::bay:
                if (look.bay_chrome) set(pl, {0.92f, 0.92f, 0.95f}, 2, 8);
                else if (look.bay >= 0) set(pl, chart_rgb(look.bay), 2, 0);
                break;
            default: break;
        }
    }
    if (any_worn)
        for (size_t k = 0; k < m.parts.size(); ++k) {
            const DrawPart& p = m.parts[k];
            const auto it = worn->find(p.node);
            if (it == worn->end() || it->second >= 2 || !def->is_interior(p.node)) continue;
            const Rgb w = interior_wear(it->second);
            PartLook& pl = out[k];
            if (pl.mode == 0) {
                if (p.texture >= 0) { pl.color[0] = w[0]; pl.color[1] = w[1]; pl.color[2] = w[2]; pl.mode = 1; }
                else {
                    pl.color[0] = p.color[0] * w[0]; pl.color[1] = p.color[1] * w[1]; pl.color[2] = p.color[2] * w[2];
                    pl.mode = 2;
                }
                pl.color[3] = 1;
            } else
                for (int i = 0; i < 3; ++i) pl.color[i] *= w[size_t(i)];
        }
    return out;
}

Model underglow_model() {
    Model m;
    m.name = "underglow";
    const float q[4][2] = {{-0.5f, -0.5f}, {0.5f, -0.5f}, {0.5f, 0.5f}, {-0.5f, 0.5f}};
    const int tri[6] = {0, 1, 2, 0, 2, 3};
    for (int i : tri) {
        Vertex v{};
        v.pos[0] = q[i][0]; v.pos[1] = 0; v.pos[2] = q[i][1];
        v.normal[1] = 1;
        v.uv[0] = q[i][0] + 0.5f; v.uv[1] = q[i][1] + 0.5f;
        m.vertices.push_back(v);
    }
    DrawPart p;
    p.node = "underglow";
    p.first = 0; p.count = 6;
    p.texture = 0;
    p.glow = true;
    p.color[0] = p.color[1] = p.color[2] = 1;
    m.parts.push_back(p);
    Image img;
    img.width = img.height = 64;
    img.rgba.resize(64 * 64 * 4);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x) {  // a rounded box of light: full under the car, soft towards the edge
            const float dx = std::max(0.0f, std::fabs((float(x) + 0.5f) / 32.0f - 1.0f) - 0.55f) / 0.45f;
            const float dz = std::max(0.0f, std::fabs((float(y) + 0.5f) / 32.0f - 1.0f) - 0.45f) / 0.55f;
            const float f = std::clamp(1.0f - std::sqrt(dx * dx + dz * dz), 0.0f, 1.0f);
            const uint8_t v = uint8_t(std::lround(255.0f * f * f));
            uint8_t* px = &img.rgba[size_t(y * 64 + x) * 4];
            px[0] = px[1] = px[2] = 255; px[3] = v;
        }
    m.textures.push_back(std::move(img));
    m.min = {-0.5f, 0, -0.5f};
    m.max = {0.5f, 0, 0.5f};
    return m;
}

bool look_open(const Mechanic& m, LookOption o) {
    if (m.sandbox) return true;
    switch (o) {
        case LookOption::rim_gold: return m.skill >= 3;
        case LookOption::blackout: return m.skill >= 2;
        case LookOption::bay:
        case LookOption::bay_chrome: return m.skill >= 3;
        case LookOption::underglow: {
            auto it = m.stats.find("finish:11");
            return badge_earned(m, "graveyard_shift") && it != m.stats.end() && it->second >= 1;
        }
        default: return true;
    }
}

}  // namespace gh
