#include "tyregen.h"

#include <algorithm>
#include <cmath>

namespace gh {

void TirePiece::tri(Vec3 a, Vec3 b, Vec3 c) {
    const Vec3 n = normalize(cross(b - a, c - a));
    for (const Vec3& p : {a, b, c}) verts.push_back({{p.x, p.y, p.z}, {n.x, n.y, n.z}, {0, 0}});
}

std::vector<TirePiece> make_tire(const TireSpec& spec, Vec3 c, float r, float w, float side) {
    std::vector<TirePiece> out;
    TirePiece rubber;
    std::copy(std::begin(spec.rubber), std::end(spec.rubber), std::begin(rubber.color));
    rubber.rubber = true;
    const int segs = 40;
    // cross-section (radius share, z share of half width): inner bead -> inner wall -> tread -> outer wall -> bead
    struct P { float rr, zz; };
    // lugged treads stand on a lower carcass: mud 0.95, farm bar 0.9, pulling 0.88, steel spade 0.84 (the steel band)
    const TireTread td = spec.tread;
    const float tr = td == TireTread::mud ? 0.95f : td == TireTread::bar ? 0.9f : td == TireTread::pull ? 0.88f
                   : td == TireTread::spade ? 0.84f : td == TireTread::turf ? 0.97f : td == TireTread::winter ? 0.96f : 1.0f;
    const P prof[] = {{0.6f, -0.86f}, {0.78f, -0.98f}, {0.9f, -1.0f}, {0.96f * tr, -0.92f}, {tr, -0.72f},
                      {tr, 0.72f}, {0.96f * tr, 0.92f}, {0.9f, 1.0f}, {0.78f, 0.98f}, {0.6f, 0.86f}};
    const int np = int(sizeof(prof) / sizeof(prof[0]));
    auto at = [&](float a, P q) {
        return Vec3{c.x + std::cos(a) * q.rr * r, c.y + std::sin(a) * q.rr * r, c.z + side * q.zz * w * 0.5f};
    };
    auto nrm = [&](float a, int i) {  // profile normal from the neighbors, turned to the angle
        const P q0 = prof[std::max(i - 1, 0)], q1 = prof[std::min(i + 1, np - 1)];
        const float dr = (q1.rr - q0.rr) * r, dz = (q1.zz - q0.zz) * w * 0.5f * side;
        // tangent (dr radial, dz axial) -> outward normal (dz radial, -dr axial)
        float nr = dz * side, nz = -dr * side;
        const float l = std::sqrt(nr * nr + nz * nz);
        if (l > 1e-6f) { nr /= l; nz /= l; }
        return Vec3{std::cos(a) * nr, std::sin(a) * nr, nz};
    };
    for (int s = 0; s < segs; ++s) {
        const float a0 = 6.2831853f * float(s) / segs, a1 = 6.2831853f * float(s + 1) / segs;
        for (int i = 0; i + 1 < np; ++i) {
            const Vec3 p00 = at(a0, prof[i]), p01 = at(a0, prof[i + 1]), p10 = at(a1, prof[i]), p11 = at(a1, prof[i + 1]);
            const Vec3 n00 = nrm(a0, i), n01 = nrm(a0, i + 1), n10 = nrm(a1, i), n11 = nrm(a1, i + 1);
            auto v = [&](Vec3 p, Vec3 n) { rubber.verts.push_back({{p.x, p.y, p.z}, {n.x, n.y, n.z}, {0, 0}}); };
            v(p00, n00); v(p10, n10); v(p11, n11);
            v(p00, n00); v(p11, n11); v(p01, n01);
        }
    }
    // keep the winding facing out whichever side the wheel is on
    if (side < 0)
        for (size_t i = 0; i + 2 < rubber.verts.size(); i += 3) std::swap(rubber.verts[i + 1], rubber.verts[i + 2]);
    // one lug: a box across the tread from z0 to z1 (half-width shares), da half its angular width, skew turns its
    // far end round the tire (chevrons), standing from radius r0 to r1
    auto lug = [&](float a, float da, float z0, float z1, float r0, float r1, float skew) {
        Vec3 q[8];
        int n = 0;
        for (float rr : {r0, r1})
            for (float sa : {-1.0f, 1.0f})
                for (float zz : {z0, z1}) {
                    const float aa = a + sa * da + skew * (zz - z0) / std::max(1e-3f, z1 - z0);
                    q[n++] = {c.x + std::cos(aa) * rr, c.y + std::sin(aa) * rr, c.z + side * zz * w * 0.5f};
                }
        // q index: (rr)(aa)(zz) bits 4 2 1
        TirePiece& m = rubber;
        m.quad(q[4], q[6], q[7], q[5]);  // top
        m.quad(q[0], q[4], q[5], q[1]);  // leading face
        m.quad(q[2], q[3], q[7], q[6]);  // trailing face
        m.quad(q[0], q[2], q[6], q[4]);  // z0 side
        m.quad(q[1], q[5], q[7], q[3]);  // z1 side
    };
    const float two_pi = 6.2831853f;
    if (td == TireTread::mud) {  // two staggered rows of lugs across the tread
        const int lugs = 22;
        for (int s = 0; s < lugs; ++s)
            for (int row = 0; row < 2; ++row)
                lug(two_pi * (float(s) + (row ? 0.5f : 0.0f)) / lugs, two_pi * 0.32f / lugs, row ? -0.72f : -0.05f, row ? 0.05f : 0.72f,
                    tr * r - 0.2f, r, 0);
    } else if (td == TireTread::bar || td == TireTread::pull) {  // chevron half-bars from the middle out to each shoulder
        const bool pull = td == TireTread::pull;
        const int lugs = pull ? 14 : 20;
        const float skew = pull ? 0.03f : 0.11f;
        for (int s = 0; s < lugs; ++s)
            for (int row = 0; row < 2; ++row) {
                const float a = two_pi * (float(s) + (row ? 0.5f : 0.0f)) / lugs;
                const float da = two_pi * (pull ? 0.16f : 0.12f) / lugs;
                if (row) lug(a, da, -0.92f, 0.04f, tr * r - 0.2f, r, skew * -1);  // mirrored: z runs the other way
                else lug(a, da, -0.04f, 0.92f, tr * r - 0.2f, r, skew);
            }
    } else if (td == TireTread::spade) {  // steel spade lugs straight across, a few angled cleats between them
        const int lugs = 18;
        for (int s = 0; s < lugs; ++s) lug(two_pi * float(s) / lugs, two_pi * 0.07f / lugs, -0.8f, 0.8f, tr * r - 0.2f, r, 0);
    } else if (td == TireTread::rib) {  // three raised ribs round the crown
        const int segs2 = 36;
        for (float zc : {-0.45f, 0.0f, 0.45f})
            for (int s = 0; s < segs2; ++s)
                lug(two_pi * (float(s) + 0.5f) / segs2, two_pi * 0.5f / segs2, zc - 0.09f, zc + 0.09f, r - 0.3f, r * 1.035f, 0);
    } else if (td == TireTread::turf) {  // shallow little blocks, three rows
        const int lugs = 34;
        for (int s = 0; s < lugs; ++s)
            for (int row = 0; row < 3; ++row)
                lug(two_pi * (float(s) + (row == 1 ? 0.5f : 0.0f)) / lugs, two_pi * 0.3f / lugs, -0.75f + row * 0.52f, -0.29f + row * 0.52f,
                    tr * r - 0.2f, r, 0);
    } else if (td == TireTread::winter) {  // a snow tire: four staggered rows of small blocks, angled like a V, and
        // big shoulder blocks that stand out past the wall's top (what shows from the side)
        const int lugs = 30;
        for (int s = 0; s < lugs; ++s) {
            const float a = two_pi * float(s) / lugs, da = two_pi * 0.28f / lugs;
            lug(a, da, -0.56f, -0.1f, tr * r - 0.2f, r, two_pi * 0.12f / lugs);
            lug(a + two_pi * 0.5f / lugs, da, 0.1f, 0.56f, tr * r - 0.2f, r, -two_pi * 0.12f / lugs);
            lug(a + two_pi * 0.5f / lugs, two_pi * 0.34f / lugs, -0.98f, -0.64f, tr * r - 0.25f, r * 0.995f, 0);
            lug(a, two_pi * 0.34f / lugs, 0.64f, 0.98f, tr * r - 0.25f, r * 0.995f, 0);
        }
    }
    out.push_back(std::move(rubber));
    // the stripe rings, just proud of the outer wall
    for (const auto& g : spec.rings) {
        TirePiece pc;
        std::copy(std::begin(g.color), std::end(g.color), std::begin(pc.color));
        auto zof = [&](float rr) {  // on the outer wall's slope, a hair proud
            for (int i = 6; i + 1 < np; ++i)
                if ((prof[i].rr - rr) * (prof[i + 1].rr - rr) <= 0) {
                    const float t = (rr - prof[i].rr) / (prof[i + 1].rr - prof[i].rr);
                    return prof[i].zz + t * (prof[i + 1].zz - prof[i].zz);
                }
            return 1.0f;
        };
        const float z0 = c.z + side * (zof(g.from) * w * 0.5f + 0.12f), z1 = c.z + side * (zof(g.to) * w * 0.5f + 0.12f);
        const Vec3 n{0, 0, side};
        for (int s = 0; s < segs; ++s) {
            const float a0 = 6.2831853f * float(s) / segs, a1 = 6.2831853f * float(s + 1) / segs;
            const Vec3 p00{c.x + std::cos(a0) * g.from * r, c.y + std::sin(a0) * g.from * r, z0},
                p01{c.x + std::cos(a0) * g.to * r, c.y + std::sin(a0) * g.to * r, z1},
                p10{c.x + std::cos(a1) * g.from * r, c.y + std::sin(a1) * g.from * r, z0},
                p11{c.x + std::cos(a1) * g.to * r, c.y + std::sin(a1) * g.to * r, z1};
            auto v = [&](Vec3 p) { pc.verts.push_back({{p.x, p.y, p.z}, {n.x, n.y, n.z}, {0, 0}}); };
            if (side > 0) { v(p00); v(p10); v(p11); v(p00); v(p11); v(p01); }
            else { v(p00); v(p11); v(p10); v(p00); v(p01); v(p11); }
        }
        out.push_back(std::move(pc));
    }
    return out;
}

const char* tire_tread_name(TireTread t) {
    static const char* n[kTireTreads] = {"Smooth", "Street", "Mud", "Bar Lug", "Ribbed", "Turf", "Pulling", "Steel Spade", "Winter"};
    const int i = int(t);
    return i >= 0 && i < kTireTreads ? n[i] : "Street";
}

const std::vector<std::string>& stripe_styles() {
    static const std::vector<std::string> s = {"wide", "thin", "double", "redline", "goldline", "portawall"};
    return s;
}

TireSpec stripe_spec(const std::string& st, TireSpec t) {
    auto ring = [&](float a, float b, float r, float g, float bl) {
        TireRing x;
        x.from = a; x.to = b;
        x.color[0] = r; x.color[1] = g; x.color[2] = bl;
        t.rings.push_back(x);
    };
    if (st == "wide") ring(0.66f, 0.84f, 0.93f, 0.92f, 0.88f);
    else if (st == "thin") ring(0.80f, 0.845f, 0.93f, 0.92f, 0.88f);
    else if (st == "double") { ring(0.75f, 0.785f, 0.93f, 0.92f, 0.88f); ring(0.815f, 0.85f, 0.93f, 0.92f, 0.88f); }
    else if (st == "redline") ring(0.855f, 0.885f, 0.78f, 0.1f, 0.08f);
    else if (st == "goldline") ring(0.83f, 0.865f, 0.86f, 0.68f, 0.24f);
    else if (st == "portawall") ring(0.63f, 0.82f, 0.93f, 0.92f, 0.88f);
    return t;
}

namespace {
bool rgb_from(const nlohmann::json& j, float* out) {
    if (!j.is_array() || j.size() != 3) return false;
    for (int i = 0; i < 3; ++i) {
        if (!j[size_t(i)].is_number()) return false;
        out[i] = std::clamp(j[size_t(i)].get<float>(), 0.0f, 1.0f);
    }
    out[3] = 1;
    return true;
}
}  // namespace

bool tire_spec_from_json(const nlohmann::json& j, TireSpec& out, std::string& error) {
    if (!j.is_object()) { error = "tire: not an object"; return false; }
    TireSpec t;
    const std::string tread = j.value("tread", std::string("street"));
    if (tread == "smooth") t.tread = TireTread::smooth;
    else if (tread == "street") t.tread = TireTread::street;
    else if (tread == "mud") t.tread = TireTread::mud;
    else if (tread == "bar") t.tread = TireTread::bar;
    else if (tread == "rib") t.tread = TireTread::rib;
    else if (tread == "turf") t.tread = TireTread::turf;
    else if (tread == "pull") t.tread = TireTread::pull;
    else if (tread == "spade") t.tread = TireTread::spade;
    else if (tread == "winter") t.tread = TireTread::winter;
    else { error = "tire: unknown tread '" + tread + "'"; return false; }
    if (j.contains("rubber") && !rgb_from(j["rubber"], t.rubber)) { error = "tire: rubber is [r, g, b]"; return false; }
    if (j.contains("rings")) {
        if (!j["rings"].is_array() || j["rings"].size() > 8) { error = "tire: rings is a list of up to 8"; return false; }
        for (const auto& r : j["rings"]) {
            TireRing x;
            if (!r.is_object() || !r.contains("from") || !r.contains("to") || !r["from"].is_number() || !r["to"].is_number()) {
                error = "tire: a ring needs from and to"; return false;
            }
            x.from = std::clamp(r["from"].get<float>(), 0.6f, 0.98f);
            x.to = std::clamp(r["to"].get<float>(), 0.6f, 0.98f);
            if (x.to <= x.from) { error = "tire: a ring's to must be past its from"; return false; }
            if (r.contains("color") && !rgb_from(r["color"], x.color)) { error = "tire: ring color is [r, g, b]"; return false; }
            t.rings.push_back(x);
        }
    }
    out = t;
    return true;
}

nlohmann::json tire_spec_to_json(const TireSpec& t) {
    nlohmann::json j;
    static const char* ids[kTireTreads] = {"smooth", "street", "mud", "bar", "rib", "turf", "pull", "spade", "winter"};
    j["tread"] = ids[std::clamp(int(t.tread), 0, kTireTreads - 1)];
    j["rubber"] = {t.rubber[0], t.rubber[1], t.rubber[2]};
    j["rings"] = nlohmann::json::array();
    for (const auto& r : t.rings) j["rings"].push_back({{"from", r.from}, {"to", r.to}, {"color", {r.color[0], r.color[1], r.color[2]}}});
    return j;
}

}  // namespace gh
