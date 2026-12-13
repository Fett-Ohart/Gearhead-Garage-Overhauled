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
    const float tr = spec.tread == TireTread::mud ? 0.95f : 1.0f;  // the mud tyre's lugs stand on a lower carcass
    const P prof[] = {{0.6f, -0.86f}, {0.78f, -0.98f}, {0.9f, -1.0f}, {0.96f * tr, -0.92f}, {tr, -0.72f},
                      {tr, 0.72f}, {0.96f * tr, 0.92f}, {0.9f, 1.0f}, {0.78f, 0.98f}, {0.6f, 0.86f}};
    const int np = int(sizeof(prof) / sizeof(prof[0]));
    auto at = [&](float a, P q) {
        return Vec3{c.x + std::cos(a) * q.rr * r, c.y + std::sin(a) * q.rr * r, c.z + side * q.zz * w * 0.5f};
    };
    auto nrm = [&](float a, int i) {  // profile normal from the neighbours, turned to the angle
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
    if (spec.tread == TireTread::mud) {  // two staggered rows of lugs across the tread, plus shoulder lugs
        const int lugs = 22;
        for (int s = 0; s < lugs; ++s) {
            for (int row = 0; row < 2; ++row) {
                const float a = 6.2831853f * (float(s) + (row ? 0.5f : 0.0f)) / lugs, da = 6.2831853f * 0.32f / lugs;
                const float z0 = row ? -0.72f : -0.05f, z1 = row ? 0.05f : 0.72f;
                const float r0 = tr * r - 0.2f, r1 = r + 0.0f;
                Vec3 q[8];
                int n = 0;
                for (float rr : {r0, r1})
                    for (float aa : {a - da, a + da})
                        for (float zz : {z0, z1}) q[n++] = {c.x + std::cos(aa) * rr, c.y + std::sin(aa) * rr, c.z + side * zz * w * 0.5f};
                // q index: (rr)(aa)(zz) bits 4 2 1
                TirePiece& m = rubber;
                m.quad(q[4], q[6], q[7], q[5]);  // top
                m.quad(q[0], q[4], q[5], q[1]);  // leading face
                m.quad(q[2], q[3], q[7], q[6]);  // trailing face
                m.quad(q[0], q[2], q[6], q[4]);  // z0 side
                m.quad(q[1], q[5], q[7], q[3]);  // z1 side
            }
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
    j["tread"] = t.tread == TireTread::smooth ? "smooth" : t.tread == TireTread::mud ? "mud" : "street";
    j["rubber"] = {t.rubber[0], t.rubber[1], t.rubber[2]};
    j["rings"] = nlohmann::json::array();
    for (const auto& r : t.rings) j["rings"].push_back({{"from", r.from}, {"to", r.to}, {"color", {r.color[0], r.color[1], r.color[2]}}});
    return j;
}

}  // namespace gh
