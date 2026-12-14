#include "stance.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include <SDL3/SDL.h>

namespace gh {

namespace {

std::string lower(const std::string& s) {
    std::string n;
    for (char c : s) n += char(c >= 'A' && c <= 'Z' ? c + 32 : c);
    return n;
}

bool has(const std::string& n, const char* w) { return n.find(w) != std::string::npos; }

// A mesh node that is part of a wheel: tire, rim, the stock wheel (chassis nodes "^...").
bool wheel_like(const std::string& node) {
    const std::string n = lower(node);
    return !n.empty() && n[0] == '^' &&
           (has(n, "wheel") || has(n, "whl") || has(n, "tire") || has(n, "tyre") || has(n, "rim"));
}

// Things that stay with the wheels when the body moves: hubs, brakes, axles.
bool stays_with_wheel(const CarDef& def, const std::string& node) {
    if (std::find(def.with_wheel.begin(), def.with_wheel.end(), node) != def.with_wheel.end()) return true;
    const std::string n = lower(node);
    return has(n, "brake") || has(n, "hub") || has(n, "axle") || has(n, "drum") || has(n, "rotor") ||
           has(n, "caliper") || has(n, "spindle") || has(n, "knuckle");
}

struct Box {
    Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    bool empty() const { return lo.x > hi.x; }
    void add(const Box& b) {
        lo = {std::min(lo.x, b.lo.x), std::min(lo.y, b.lo.y), std::min(lo.z, b.lo.z)};
        hi = {std::max(hi.x, b.hi.x), std::max(hi.y, b.hi.y), std::max(hi.z, b.hi.z)};
    }
    Vec3 mid() const { return (lo + hi) * 0.5f; }
};

Box part_box(const Model& m, const DrawPart& p) {
    Box b;
    for (uint32_t i = p.first; i < p.first + p.count && i < m.vertices.size(); ++i) {
        const float* v = m.vertices[i].pos;
        b.lo = {std::min(b.lo.x, v[0]), std::min(b.lo.y, v[1]), std::min(b.lo.z, v[2])};
        b.hi = {std::max(b.hi.x, v[0]), std::max(b.hi.y, v[1]), std::max(b.hi.z, v[2])};
    }
    return b;
}

struct Spot {
    Vec3 c;
    float r = 0;
    bool front = false;
    float grow = 0;             // how much the tire's outer radius grew: the axle rises by this
    std::vector<std::string> nodes;
    std::map<std::string, Box> boxes;  // each node's own box
};

Mat4 shift_y(float dy) { return translate({0, dy, 0}); }

}  // namespace

bool stance_step_known(const std::string& step) {
    for (const char* s : kStanceSteps) if (step == s) return true;
    return false;
}

const char* stance_step_label(const std::string& step) {
    if (step == "slammed") return "Slammed";
    if (step == "lowered") return "Lowered";
    if (step == "rake") return "Rake";
    if (step == "lifted") return "Lifted";
    if (step == "biglift") return "Big Lift";
    return "Stock";
}

void stance_step_rise(const std::string& step, float& front, float& back) {
    // 1 inch = 1.63 units. Lowered 2.5 in, slammed 4.5 in, rake 2 in down at the nose and 2.5 in up at the tail,
    // lifted 4 in, big lift 7 in: each one plain to see next to stock in the workshop and on the lot.
    front = back = 0;
    if (step == "slammed") front = back = -7.3f;
    else if (step == "lowered") front = back = -4.1f;
    else if (step == "rake") { front = -3.3f; back = 4.1f; }
    else if (step == "lifted") front = back = 6.5f;
    else if (step == "biglift") front = back = 11.4f;
}

float tyre_size_scale(int size) { return size >= 2 ? 1.24f : size == 1 ? 1.12f : 1.0f; }

const char* tyre_size_label(int size) { return size >= 2 ? "Huge" : size == 1 ? "Big" : "Stock"; }

std::string tyre_label(int size, bool wide) {
    if (size <= 0) return wide ? "Wide" : "";
    return std::string(tyre_size_label(size)) + (wide ? " Wide" : "");
}

float tyre_price_factor(int size, bool wide) {
    return (size >= 2 ? 1.8f : size == 1 ? 1.35f : 1.0f) * (wide ? 1.25f : 1.0f);
}

int arch_room_of(const CarDef& def) {
    if (def.arch_room >= 0) return def.arch_room;
    const bool truck = def.cls == "work" || def.cls == "offroad" || def.kind_id == "rig" ||
                       std::find(def.tags.begin(), def.tags.end(), "truck") != def.tags.end();
    return truck ? 2 : 1;  // Big fits everything; Huge fits trucks and off-road without a lift
}

std::string tyre_fit_problem(const CarDef& def, const std::string& step, int size) {
    if (size > 0 && step == "slammed") return "Slammed takes Stock tires only";
    if (size >= 2 && step != "lifted" && step != "biglift" && arch_room_of(def) < 2) return "Huge tires need a lift";
    return "";
}

StanceLook stance_of(const CarDef& def, const std::vector<OwnedPart>& fitted) {
    StanceLook look;
    for (const auto& f : fitted) {
        const PartDef* d = def.part(f.id);
        if (!d) continue;
        if (!d->stance_step.empty() && stance_step_known(d->stance_step)) look.step = d->stance_step;
        if (d->sizes && !d->mesh.empty()) look.tires[d->mesh] = {std::clamp(f.size, 0, 2), f.wide};
    }
    return look;
}

void stance_draw(const Model& model, const CarDef& def, const StanceLook& look, StanceDraw& out) {
    out = StanceDraw{};
    if (!look.any()) return;
    // Sized tire nodes and stance kit nodes (kits are drawn where they belong when fitted: they never move).
    std::map<std::string, bool> sized_node, kit_node, custom_node;
    for (const auto& p : def.parts) {
        if (p.custom && !p.mesh.empty()) custom_node[p.mesh] = true;
        if (p.sizes && !p.mesh.empty()) sized_node[p.mesh] = true;
        if (!p.stance_step.empty() && !p.mesh.empty()) kit_node[p.mesh] = true;
    }
    // Wheel spots.
    std::vector<Spot> spots;
    std::vector<Box> spot_box;
    auto in_spot = [&](const std::string& node) {
        if (sized_node.count(node) || wheel_like(node)) return true;
        for (const auto& w : def.wheels) if (w.node == node) return true;
        return false;
    };
    if (!def.wheels.empty())
        for (const auto& w : def.wheels) {
            Spot s;
            s.c = {w.at[0], w.at[1], w.at[2]};
            s.r = w.radius;
            spots.push_back(s);
            spot_box.push_back(Box{});
        }
    for (const auto& p : model.parts) {
        if (p.photo_model || !in_spot(p.node)) continue;  // custom parts count too (open_state marks them)
        Box b = part_box(model, p);
        if (b.empty()) continue;
        const Vec3 c = b.mid();
        int best = -1;
        float bd = 1e30f;
        for (size_t k = 0; k < spots.size(); ++k) {
            const Vec3 sc = def.wheels.empty() ? spot_box[k].mid() : spots[k].c;
            const float d = std::fabs(sc.x - c.x) + std::fabs(sc.z - c.z);
            if (d < bd) { bd = d; best = int(k); }
        }
        const float reach = def.wheels.empty() ? 40.0f : std::max(40.0f, spots[size_t(std::max(best, 0))].r * 1.5f);
        if (best < 0 || bd > reach) {
            if (!def.wheels.empty()) continue;
            spots.push_back(Spot{});
            spot_box.push_back(Box{});
            best = int(spots.size()) - 1;
        }
        if (!spots[size_t(best)].boxes.count(p.node)) spots[size_t(best)].nodes.push_back(p.node);
        spots[size_t(best)].boxes[p.node].add(b);
        spot_box[size_t(best)].add(b);
    }
    if (spots.empty()) return;
    float mean_x = 0;
    for (size_t k = 0; k < spots.size(); ++k) {
        if (def.wheels.empty()) {
            spots[k].c = spot_box[k].mid();
            spots[k].r = (spot_box[k].hi.y - spot_box[k].lo.y) * 0.5f;
        }
        mean_x += spots[k].c.x;
    }
    mean_x /= float(spots.size());
    const float mid_z = model.center().z;
    // Tires: grow from the bead, widen along the axle; rims beside a wide tire widen too.
    for (auto& s : spots) {
        s.front = s.c.x < mean_x;  // x runs to the back
        if (s.r <= 0) continue;
        bool wide = false, sized = false;
        float inner = s.c.z;
        // Where the wheel stands: the bottom of the vehicle's own wheel (the car rests on it).
        float ground = 1e30f, low = 1e30f;
        for (const auto& n : s.nodes)
            if (!look.tires.count(n) && !sized_node.count(n) && !custom_node.count(n)) ground = std::min(ground, s.boxes[n].lo.y);
        for (const auto& n : s.nodes) {
            auto t = look.tires.find(n);
            if (t == look.tires.end()) continue;
            const Box& tb = s.boxes[n];
            const Vec3 tc = tb.mid();
            const float tr = (tb.hi.y - tb.lo.y) * 0.5f;
            if (tr <= 0) continue;
            const float scale = tyre_size_scale(t->second.size);
            const float bead = 0.6f * tr;
            const float k = (scale * tr - bead) / (tr - bead);
            inner = tc.z > mid_z ? tb.lo.z : tb.hi.z;
            if (scale != 1.0f || t->second.wide)
                out.deform[n] = {tc.x, tc.y, tc.z, bead, k, t->second.wide ? kWideTyre : 1.0f, 1.0f, inner};
            low = std::min(low, tc.y - scale * tr);
            sized = true;
            wide |= t->second.wide;
        }
        // The axle rises until the (grown) tire stands where the wheel stood.
        if (sized) s.grow = (ground < 1e29f ? ground : s.c.y - s.r) - low;
        if (wide)
            for (const auto& n : s.nodes)
                if (!out.deform.count(n)) out.deform[n] = {s.c.x, s.c.y, s.c.z, 1e9f, 1.0f, kWideRim, 1.0f, inner};
    }
    // Axles: front and back, where they are and how much they rose.
    float fx = 0, bx = 0, fg = 0, bg = 0;
    int fn = 0, bn = 0;
    for (const auto& s : spots) {
        if (s.front) { fx += s.c.x; fg += s.grow; ++fn; }
        else { bx += s.c.x; bg += s.grow; ++bn; }
    }
    if (fn) { fx /= float(fn); fg /= float(fn); }
    if (bn) { bx /= float(bn); bg /= float(bn); }
    if (!fn) { fx = bx - 1; fg = bg; }
    if (!bn) { bx = fx + 1; bg = fg; }
    float sf = 0, sb = 0;
    stance_step_rise(look.step, sf, sb);
    if (sf < 0 || sb < 0) {  // a drop tucks the tire just inside the arch, never deep into the fender
        std::map<std::string, bool> wheel_node;
        for (const auto& sp : spots) for (const auto& n : sp.nodes) wheel_node[n] = true;
        float gap[2] = {1e30f, 1e30f};  // front, back: the least room over a tire
        for (const auto& sp : spots) {
            if (sp.r <= 0) continue;
            float lo_z = 1e30f, hi_z = -1e30f;
            for (const auto& [n, b] : sp.boxes) { lo_z = std::min(lo_z, b.lo.z); hi_z = std::max(hi_z, b.hi.z); }
            float arch = 1e30f;
            for (const auto& p : model.parts) {
                if (!p.paint || wheel_node.count(p.node) || custom_node.count(p.node)) continue;
                for (uint32_t k = p.first; k < p.first + p.count && k < model.vertices.size(); ++k) {
                    const float* v = model.vertices[k].pos;
                    if (std::fabs(v[0] - sp.c.x) > 0.3f * sp.r || v[2] < lo_z || v[2] > hi_z || v[1] <= sp.c.y) continue;
                    arch = std::min(arch, v[1]);
                }
            }
            if (arch < 1e29f) {  // (no arch over it: the cap is left off)
                float& g = gap[sp.front ? 0 : 1];
                g = std::min(g, arch - (sp.c.y + sp.r + sp.grow));
            }
        }
        float tire_r = 0;
        for (const auto& sp : spots) tire_r = std::max(tire_r, sp.r);
        const float kTuck = 0.14f * tire_r;  // a slammed tire tucks about a seventh of its height up inside the lip
        // the room caps the deepest drop (Slammed); the others keep their share of it, so each step still shows
        float slam_f = 0, slam_b = 0;
        stance_step_rise("slammed", slam_f, slam_b);
        auto cap = [&](float r, float g, float slam) {
            if (r >= 0 || g >= 1e29f || slam >= 0) return r;
            const float room = std::max(g + kTuck, 0.0f);
            return -std::min(-r, room * (r / slam));
        };
        sf = cap(sf, gap[0], slam_f);
        sb = cap(sb, gap[1], slam_b);
    }
    const float rf = sf + fg, rb = sb + bg;
    // The body: lifted (or dropped) at each axle, a straight line between them (a slight tilt for a rake).
    Mat4 body;
    const float slope = std::fabs(bx - fx) > 1e-3f ? (rb - rf) / (bx - fx) : 0.0f;
    body.m[1] = slope;
    body.m[13] = rf - slope * fx;
    std::map<std::string, const Spot*> node_spot;
    for (const auto& s : spots) for (const auto& n : s.nodes) node_spot[n] = &s;
    for (const auto& p : model.parts) {
        if (out.node_xf.count(p.node)) continue;
        if (auto it = node_spot.find(p.node); it != node_spot.end()) {
            out.node_xf[p.node] = shift_y(it->second->grow);
        } else if (kit_node.count(p.node)) {
            continue;
        } else if (stays_with_wheel(def, p.node)) {
            Box b = part_box(model, p);
            const float x = b.empty() ? fx : b.mid().x;
            out.node_xf[p.node] = shift_y(std::fabs(x - fx) < std::fabs(x - bx) ? fg : bg);
        } else {
            out.node_xf[p.node] = body;
        }
    }
    out.top_rise = std::max({rf, rb, 0.0f});
    out.any = true;
}

Vec3 stance_point(const StanceDraw& d, const std::string& node, Vec3 p) {
    auto it = d.node_xf.find(node);
    return it == d.node_xf.end() ? p : it->second.point(p);
}

}  // namespace gh
