#include "autoparts.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <sstream>

#include "kinds.h"
#include "stance.h"

namespace gh {

namespace {

bool has_tag(const CarDef& def, const char* t) { return std::find(def.tags.begin(), def.tags.end(), t) != def.tags.end(); }

// ---- tiny mesh builder (car space, plain colours)

struct Mesh {
    std::vector<Vertex> v;
    void tri(Vec3 a, Vec3 b, Vec3 c) {
        const Vec3 n = normalize(cross(b - a, c - a));
        for (const Vec3& p : {a, b, c}) v.push_back({{p.x, p.y, p.z}, {n.x, n.y, n.z}, {0, 0}});
    }
    void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d) { tri(a, b, c); tri(a, c, d); }
    // An upright tube from y0 to y1 around (x, z).
    void tube(float x, float z, float y0, float y1, float r, int sides = 10) {
        for (int i = 0; i < sides; ++i) {
            const float a0 = 6.2831853f * float(i) / float(sides), a1 = 6.2831853f * float(i + 1) / float(sides);
            const Vec3 p0{x + r * std::cos(a0), y0, z + r * std::sin(a0)}, p1{x + r * std::cos(a1), y0, z + r * std::sin(a1)};
            const Vec3 q0{p0.x, y1, p0.z}, q1{p1.x, y1, p1.z};
            quad(p0, q0, q1, p1);
            tri({x, y1, z}, q1, q0);
            tri({x, y0, z}, p0, p1);
        }
    }
    void box(Vec3 lo, Vec3 hi) {
        const Vec3 a{lo.x, lo.y, lo.z}, b{hi.x, lo.y, lo.z}, c{hi.x, lo.y, hi.z}, d{lo.x, lo.y, hi.z};
        const Vec3 e{lo.x, hi.y, lo.z}, f{hi.x, hi.y, lo.z}, g{hi.x, hi.y, hi.z}, h{lo.x, hi.y, hi.z};
        quad(a, b, c, d); quad(e, h, g, f); quad(a, e, f, b); quad(d, c, g, h); quad(a, d, h, e); quad(b, f, g, c);
    }
};

struct Piece { Mesh mesh; float color[4]; };

constexpr float kYellow[4] = {0.92f, 0.72f, 0.10f, 1}, kChrome[4] = {0.82f, 0.82f, 0.85f, 1},
                kRed[4] = {0.78f, 0.12f, 0.10f, 1}, kIron[4] = {0.16f, 0.16f, 0.17f, 1};

const char* step_noun(const std::string& s) {
    if (s == "slammed") return "Slam Kit";
    if (s == "lowered") return "Lowering Kit";
    if (s == "rake") return "Rake Kit";
    if (s == "lifted") return "Lift Kit";
    return "Big Lift Kit";
}

int step_index(const std::string& s) {
    for (int i = 0; i < 5; ++i) if (s == kStanceSteps[i]) return i;
    return -1;
}

// What each kit is made of at each wheel, placed for the body height it gives. Bolts: the top mounts.
void build_kit(const std::string& step, const std::vector<WheelSpot>& spots, std::vector<Piece>& out,
               std::vector<std::array<float, 3>>* bolts) {
    if (spots.empty()) return;
    float mean_x = 0, mean_z = 0;
    for (const auto& s : spots) { mean_x += s.pos.x; mean_z += s.pos.z; }
    mean_x /= float(spots.size());
    mean_z /= float(spots.size());
    float rf = 0, rb = 0;
    stance_step_rise(step, rf, rb);
    Piece shock{{}, {kYellow[0], kYellow[1], kYellow[2], 1}}, shaft{{}, {kChrome[0], kChrome[1], kChrome[2], 1}},
        spring{{}, {kRed[0], kRed[1], kRed[2], 1}}, iron{{}, {kIron[0], kIron[1], kIron[2], 1}};
    for (const auto& s : spots) {
        const bool front = s.pos.x < mean_x;
        const float rise = front ? rf : rb, r = s.radius;
        const float side = s.pos.z < mean_z ? -1.0f : 1.0f;
        const float z = s.pos.z - side * (s.width * 0.5f + 3.0f);  // just inside the tyre
        const float x = s.pos.x;
        if (rise > 0) {  // lift: long shocks to the raised body, blocks on the back axle, spacers up front
            const float y0 = s.pos.y - 0.1f * r, y1 = s.pos.y + 0.8f * r + rise, ym = (y0 + y1) * 0.5f;
            shock.mesh.tube(x, z, y0, ym, 1.9f);
            shaft.mesh.tube(x, z, ym, y1, 0.9f);
            if (bolts) bolts->push_back({x, y1, z});
            if (step == "biglift") {  // dual shocks a corner
                shock.mesh.tube(x + 0.35f * r, z, y0, ym, 1.9f);
                shaft.mesh.tube(x + 0.35f * r, z, ym, y1, 0.9f);
            }
            if (front) spring.mesh.tube(x - 0.3f * r, z, s.pos.y + 0.55f * r, s.pos.y + 0.55f * r + rise * 0.8f, 3.6f, 12);
            else {
                iron.mesh.box({x - 0.3f * r, s.pos.y + 0.3f * r, z - 2.2f}, {x + 0.3f * r, s.pos.y + 0.3f * r + rise * 0.7f, z + 2.2f});
                if (bolts) bolts->push_back({x, s.pos.y + 0.3f * r + rise * 0.7f, z});
            }
        } else {  // lowering springs: short and stout behind the wheel
            const float y0 = s.pos.y + 0.2f * r, y1 = std::max(y0 + 2.0f, s.pos.y + 0.75f * r + rise);
            spring.mesh.tube(x, z, y0, y1, 3.4f, 12);
            if (bolts) bolts->push_back({x, y1, z});
        }
    }
    for (Piece* p : {&shock, &shaft, &spring, &iron})
        if (!p->mesh.v.empty()) out.push_back(*p);
}

std::string mesh_node(const std::string& step) { return "^stance_" + step; }

}  // namespace

// The class from talk/vehicles.txt (the official cars have none in car.json). Cached per pack.
std::string listed_class(const AssetPack* pack, const std::string& folder) {
    static const AssetPack* cached = nullptr;
    static std::map<std::string, std::string> rows;
    if (!pack) return "";
    if (cached != pack) {
        cached = pack;
        rows.clear();
        if (auto b = pack->read_bytes("talk/vehicles.txt")) {
            std::istringstream in(std::string(b->begin(), b->end()));
            std::string line;
            while (std::getline(in, line)) {
                if (line.empty() || line[0] == ';') continue;
                std::vector<std::string> cols;
                std::istringstream ls(line);
                std::string c;
                while (std::getline(ls, c, '|')) {
                    const auto a = c.find_first_not_of(" \t\r"), b = c.find_last_not_of(" \t\r");
                    cols.push_back(a == std::string::npos ? "" : c.substr(a, b - a + 1));
                }
                if (cols.size() < 3) continue;
                std::string f = cols[0];
                for (auto& ch : f) ch = (char)std::tolower((unsigned char)ch);
                rows[f] = cols[2];
            }
        }
    }
    std::string f = folder;
    for (auto& ch : f) ch = (char)std::tolower((unsigned char)ch);
    auto it = rows.find(f);
    return it == rows.end() ? "" : it->second;
}

std::string stance_class_label(const CarDef& def, const AssetPack* pack) {
    if (def.kind != VehicleKind::car) return "";
    const std::string& k = def.kind_id;
    if (k == "rig" || k == "camper" || k == "rv" || k == "trailer" || k == "bike") return "";
    if (k == "atv" || k == "kart" || k == "offroad" || k == "minibike") return "Off-Road";
    const std::string c = def.cls.empty() ? listed_class(pack, def.folder) : def.cls;
    if (c == "race" || c == "holiday") return "";
    if (c == "work" || has_tag(def, "truck")) return "Truck";
    if (c == "offroad") return "Off-Road";
    if (c == "muscle") return "Muscle Car";
    if (c == "hotrod") return "Hot Rod";
    if (c == "sport") return "Sports Car";
    if (c == "luxury") return "Luxury Car";
    if (c == "family") return "Family Car";
    if (c == "cab") return "Taxi";
    if (c == "police") return "Police Car";
    return "Car";
}

std::vector<std::string> stance_steps_for(const CarDef& def, const AssetPack* pack) {
    const std::string label = stance_class_label(def, pack);
    if (label.empty()) return {};
    if (!def.stance_steps.empty()) {
        std::vector<std::string> out;
        for (const auto& s : def.stance_steps) if (stance_step_known(s)) out.push_back(s);
        return out;
    }
    if (label == "Truck" || label == "Off-Road") return {"slammed", "lowered", "lifted", "biglift"};
    if (label == "Muscle Car" || label == "Hot Rod") return {"slammed", "lowered", "rake", "lifted"};
    if (label == "Family Car" || label == "Luxury Car" || label == "Taxi" || label == "Police Car")
        return {"slammed", "lowered", "lifted", "biglift"};
    return {"slammed", "lowered", "lifted"};
}

std::vector<WheelSpot> wheel_spots(const AssetPack& pack, const CarDef& def) {
    std::vector<WheelSpot> out;
    for (const auto& w : def.wheels) out.push_back({{w.at[0], w.at[1], w.at[2]}, w.radius, w.radius * 0.6f});
    if (!out.empty()) return out;
    if (auto j = pack.load_json("parts/cars/" + def.folder + "/mounts.json"); j && j->contains("spots") && (*j)["spots"].is_array())
        for (const auto& s : (*j)["spots"]) {
            const std::string name = s.value("name", "");
            if (name.rfind("wheel_", 0) != 0 || !s.contains("pos") || !s.contains("size")) continue;
            const auto& p = s["pos"];
            const auto& z = s["size"];
            if (!p.is_array() || p.size() != 3 || !z.is_array() || z.size() != 3) continue;
            WheelSpot w;
            w.pos = {p[0].get<float>(), p[1].get<float>(), p[2].get<float>()};
            w.radius = z[1].get<float>() * 0.5f;
            w.width = z[2].get<float>();
            if (w.radius > 0) out.push_back(w);
        }
    return out;
}

void add_auto_parts(const AssetPack& pack, CarDef& def) {
    for (auto& p : def.parts)
        if (p.kit && p.name == "Lift Kit") p.name = "Lift Shocks";
    const auto steps = stance_steps_for(def, &pack);
    if (steps.empty()) return;
    const auto spots = wheel_spots(pack, def);
    if (spots.size() < 2) return;
    const std::string label = stance_class_label(def, &pack);
    uint32_t used = 0;
    for (const auto& p : def.parts) used |= p.mutex;
    uint32_t bit = 0;
    for (int b = 31; b >= 0 && !bit; --b) if (!(used & (1u << b))) bit = 1u << b;  // from the top: kits fill from 0
    // price range (worn .. perfect), like the kit lift shocks (15-160)
    const float lo[5] = {45, 30, 40, 50, 90}, hi[5] = {260, 180, 220, 300, 520};
    for (const auto& step : steps) {
        const int i = step_index(step);
        const int id = kStanceKitId0 + i;
        if (i < 0 || def.part(id)) continue;
        PartDef d;
        d.id = id;
        d.name = label + " " + step_noun(step);
        d.custom = true;
        d.region = Region::running_gear;
        d.mesh = mesh_node(step);
        d.cost_min = lo[i];
        d.cost_max = hi[i];
        d.mutex = bit;
        d.kit = true;
        d.stance_step = step;
        d.lib = "stance:" + step + ":" + label;
        d.about = std::string("Fits every ") + (label == "Car" ? "car" : label) + ". " +
                  (step == "slammed" ? "Drops it 4.5 in. Stock tyres only."
                   : step == "lowered" ? "Drops it 2.5 in."
                   : step == "rake" ? "Nose down, tail up."
                   : step == "lifted" ? "Raises it 4 in."
                                      : "Raises it 7 in. Room for Huge tyres.");
        std::vector<Piece> pieces;
        build_kit(step, spots, pieces, &d.bolts);
        def.parts.push_back(std::move(d));
    }
}

void add_auto_meshes(const AssetPack& pack, const CarDef& def, Model& model) {
    std::vector<WheelSpot> spots;
    for (const auto& p : def.parts) {
        if (p.stance_step.empty() || !auto_part_id(p.id)) continue;
        if (std::any_of(model.parts.begin(), model.parts.end(), [&](const DrawPart& d) { return d.node == p.mesh; })) continue;
        if (spots.empty()) spots = wheel_spots(pack, def);
        std::vector<Piece> pieces;
        build_kit(p.stance_step, spots, pieces, nullptr);
        for (auto& pc : pieces) {
            DrawPart d;
            d.node = p.mesh;
            d.first = uint32_t(model.vertices.size());
            d.count = uint32_t(pc.mesh.v.size());
            std::copy(std::begin(pc.color), std::end(pc.color), std::begin(d.color));
            d.open_state = true;  // aftermarket: drawn only when fitted
            model.vertices.insert(model.vertices.end(), pc.mesh.v.begin(), pc.mesh.v.end());
            model.parts.push_back(d);
        }
    }
}

}  // namespace gh
