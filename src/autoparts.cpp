#include "autoparts.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <sstream>

#include "kinds.h"
#include "model.h"
#include "stance.h"
#include "tyregen.h"

namespace gh {

namespace {

bool has_tag(const CarDef& def, const char* t) { return std::find(def.tags.begin(), def.tags.end(), t) != def.tags.end(); }

// ---- tiny mesh builder (car space, plain colors)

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
    // A tube along z from z0 to z1 around (x, y).
    void ztube(float x, float y, float z0, float z1, float r, int sides = 10) {
        const bool flip = z1 < z0;
        for (int i = 0; i < sides; ++i) {
            const float a0 = 6.2831853f * float(i) / float(sides), a1 = 6.2831853f * float(i + 1) / float(sides);
            const Vec3 p0{x + r * std::cos(a0), y + r * std::sin(a0), z0}, p1{x + r * std::cos(a1), y + r * std::sin(a1), z0};
            const Vec3 q0{p0.x, p0.y, z1}, q1{p1.x, p1.y, z1};
            if (flip) { quad(p0, p1, q1, q0); tri({x, y, z1}, q0, q1); tri({x, y, z0}, p1, p0); }
            else { quad(p0, q0, q1, p1); tri({x, y, z1}, q1, q0); tri({x, y, z0}, p0, p1); }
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
        const float z = s.pos.z - side * (s.width * 0.5f + 3.0f);  // just inside the tire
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

namespace {
void add_stance_kits(const AssetPack& pack, CarDef& def) {
    const auto steps = stance_steps_for(def, &pack);
    if (steps.empty()) return;
    const auto spots = wheel_spots(pack, def);
    if (spots.size() < 2) return;
    const std::string label = stance_class_label(def, &pack);
    uint64_t used = 0;
    for (const auto& p : def.parts) used |= p.mutex;
    uint64_t bit = 0;
    for (int b = 63; b >= 0 && !bit; --b) if (!(used & (uint64_t(1) << b))) bit = uint64_t(1) << b;  // from the top: kits fill from 0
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
                  (step == "slammed" ? "Drops it 4.5 in. Stock tires only."
                   : step == "lowered" ? "Drops it 2.5 in."
                   : step == "rake" ? "Nose down, tail up."
                   : step == "lifted" ? "Raises it 4 in."
                                      : "Raises it 7 in. Room for Huge tires.");
        std::vector<Piece> pieces;
        build_kit(step, spots, pieces, &d.bolts);
        def.parts.push_back(std::move(d));
    }
}

}  // namespace

// ---- more tire types (R2 mud, W1/D6 whitewall styles), cloned from the kit's own tires at each wheel

namespace {

struct TyreType { const char* key; const char* name; const char* stripe; float price; bool mud; int k; bool winter = false; };
// key (mesh ^<pos>tyre_<key>), name, stripe, price x the kit's whitewall, mud lugs, k (id 1150 + 10 * pos + k: 6-8 are
// the big rims), a snow tire (winter tires and block heaters, Fett 2026-12-14)
const TyreType kTyreTypes[] = {
    {"mud", "Mud Tire", "", 1.25f, true, 0},
    {"thinwall", "Thin Whitewall Tire", "thin", 1.0f, false, 1},
    {"redline", "Red-Line Tire", "redline", 1.1f, false, 2},
    {"doublewall", "Double Whitewall Tire", "double", 1.15f, false, 3},
    {"goldline", "Gold-Line Tire", "goldline", 1.2f, false, 4},
    {"portawall", "Port-a-Wall Tire", "portawall", 0.8f, false, 5},
    {"winter", "Winter Tire", "", 0.95f, false, kWinterTyreK, true},
};
constexpr int kTyreTypeCount = int(sizeof(kTyreTypes) / sizeof(kTyreTypes[0]));

// The kit's tire at a position: "^fltyre_whitewall" -> position 0..3 (fl fr bl br), or -1.
int kit_tyre_pos(const PartDef& p) {
    static const char* pos[4] = {"fl", "fr", "bl", "br"};
    if (!p.kit || p.mesh.size() < 9 || p.mesh[0] != '^') return -1;
    for (int i = 0; i < 4; ++i)
        if (p.mesh.compare(1, 2, pos[i]) == 0 && p.mesh.compare(3, 5, "tyre_") == 0) return i;
    return -1;
}

bool mud_class(const std::string& label) { return label == "Truck" || label == "Off-Road"; }
// Snow tires go on road vehicles: not on ATVs, karts, minibikes or dune buggies (their own kinds).
bool winter_tyre_kind(const CarDef& def) {
    const std::string& k = def.kind_id;
    return !(k == "atv" || k == "kart" || k == "offroad" || k == "minibike");
}

// R3 big rims: named styles, no sizes to match. The rim face is drawn bigger over the tire, so whatever tire is on
// shows as a thin low-profile band around it.
struct BigRim { const char* from; const char* name; int k; };
const BigRim kBigRims[] = {{"rim_chrome5", "Big Chrome Rim", 6}, {"rim_alloy", "Big Alloy Rim", 7}, {"rim_wire", "Big Wire Rim", 8}};
constexpr float kBigRimScale = 1.3f;

int kit_rim_pos(const PartDef& p) {
    static const char* pos[4] = {"fl", "fr", "bl", "br"};
    if (!p.kit || p.mesh.size() < 8 || p.mesh[0] != '^') return -1;
    for (int i = 0; i < 4; ++i)
        if (p.mesh.compare(1, 2, pos[i]) == 0 && p.mesh.compare(3, 4, "rim_") == 0) return i;
    return -1;
}

void add_big_rims(CarDef& def) {
    std::vector<PartDef> added;
    for (const auto& r : def.parts) {
        const int pos = kit_rim_pos(r);
        if (pos < 0) continue;
        for (const auto& b : kBigRims) {
            if (r.mesh.compare(3, std::string::npos, b.from) != 0) continue;
            const int id = kTyreTypeId0 + 10 * pos + b.k;
            if (def.part(id)) continue;
            PartDef d = r;
            d.id = id;
            static const char* pre[4] = {"Front Left ", "Front Right ", "Back Left ", "Back Right "};
            d.name = std::string(pre[pos]) + b.name;
            d.mesh = "^" + r.mesh.substr(1, 2) + "bigrim_" + std::string(b.from).substr(4);
            d.cost_min = float(int(r.cost_min * 1.6f));
            d.cost_max = float(int(r.cost_max * 1.6f));
            d.stands_for = r.stands_for;
            d.stands_for.push_back(r.id);
            d.about = "A big rim with a thin tire band showing around it.";
            added.push_back(std::move(d));
            for (auto& o : def.parts)  // anything that waits for the small rim waits for this one too
                if (std::find(o.remove_dep.begin(), o.remove_dep.end(), r.id) != o.remove_dep.end()) o.remove_dep.push_back(id);
        }
    }
    for (auto& d : added) def.parts.push_back(std::move(d));
}

void add_tyre_types(const AssetPack& pack, CarDef& def) {
    const std::string label = stance_class_label(def, &pack);
    if (label.empty()) return;  // race cars, holiday sleighs, rigs and bikes keep their own
    for (auto& p : def.parts)
        if (kit_tyre_pos(p) >= 0) p.sizes = true;  // every kit tire comes in sizes, whether or not its kit says so
    for (auto& p : def.parts)
        if (kit_tyre_pos(p) >= 0 && p.stripe.empty() && p.mesh.find("tyre_whitewall") != std::string::npos) p.stripe = "wide";
    std::vector<PartDef> added;
    for (const auto& t : def.parts) {
        const int pos = kit_tyre_pos(t);
        if (pos < 0 || t.mesh.find("tyre_whitewall") == std::string::npos) continue;  // the template: the whitewall
        const std::string pre = t.name.substr(0, t.name.rfind("Whitewall") == std::string::npos ? 0 : t.name.rfind("Whitewall"));
        for (int k = 0; k < kTyreTypeCount; ++k) {
            const TyreType& ty = kTyreTypes[k];
            if (ty.mud && !mud_class(label)) continue;
            if (ty.winter && !winter_tyre_kind(def)) continue;
            const int id = kTyreTypeId0 + 10 * pos + ty.k;
            if (def.part(id)) continue;
            PartDef d = t;
            d.id = id;
            d.name = pre + ty.name;
            d.mesh = "^" + t.mesh.substr(1, 2) + "tyre_" + ty.key;
            d.cost_min = float(int(t.cost_min * ty.price));
            d.cost_max = float(int(t.cost_max * ty.price));
            d.stripe = ty.stripe;
            d.stands_for.clear();  // a tire type of its own: nothing waits on the whitewall in particular
            d.about = ty.mud ? "Big chunky lugs. Best in Big or Huge." : ty.winter ? "Soft rubber and a blocky, siped tread that bites in snow and ice." :
                      std::string(ty.stripe) == "portawall" ? "Snap-in white rings that turn a plain tire into a whitewall." : "";
            added.push_back(std::move(d));
            for (auto& o : def.parts)  // the rim waits for this tire to come off, as it does for the template
                if (std::find(o.remove_dep.begin(), o.remove_dep.end(), t.id) != o.remove_dep.end()) o.remove_dep.push_back(id);
        }
    }
    for (auto& d : added) def.parts.push_back(std::move(d));
    add_big_rims(def);
}

// The tire types as tire specs (tyregen.h), made at the size of the kit's whitewall at that wheel.
TireSpec tire_spec_of(const TyreType& ty) {
    TireSpec t;
    if (ty.mud) t.tread = TireTread::mud;
    if (ty.winter) t.tread = TireTread::winter;
    if (*ty.stripe) t = stripe_spec(ty.stripe, t);
    return t;
}

void build_tyre(const TyreType& ty, Vec3 c, float r, float w, float side, std::vector<Piece>& out) {
    for (auto& tp : make_tire(tire_spec_of(ty), c, r, w, side)) {
        Piece pc{{}, {tp.color[0], tp.color[1], tp.color[2], 1}};
        pc.mesh.v = std::move(tp.verts);
        out.push_back(std::move(pc));
    }
}

void grow_box(Vec3& lo, Vec3& hi, const Vertex& v) {
    lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
    hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
}

const BigRim* big_rim_of(const PartDef& p) {
    if (p.id < kTyreTypeId0 || p.id >= kTyreTypeId0 + 40) return nullptr;
    const int k = (p.id - kTyreTypeId0) % 10;
    for (const auto& b : kBigRims) if (b.k == k) return &b;
    return nullptr;
}

const TyreType* tyre_type_of(const PartDef& p) {
    if (p.id < kTyreTypeId0 || p.id >= kTyreTypeId0 + 40) return nullptr;
    const int k = (p.id - kTyreTypeId0) % 10;
    for (const auto& t : kTyreTypes) if (t.k == k) return &t;
    return nullptr;
}

}  // namespace

namespace {

// W2: whitewalls on cruisers, baggers and scooters that don't have them yet: each stock "<Pos> Tire" gets a
// "<Pos> Whitewall Tire" that swaps with it (its mutex, its rules), drawn as that tire with white rings both sides.
bool bike_whitewall_class(const std::string& c) { return c == "cruiser" || c == "tourer" || c == "scooter"; }

void add_bike_whitewalls(const AssetPack& pack, CarDef& def) {
    if (def.kind != VehicleKind::bike) return;
    const std::string c = def.cls.empty() ? listed_class(&pack, def.folder) : def.cls;
    if (!bike_whitewall_class(c)) return;
    std::vector<PartDef> added;
    int slot = 0;
    for (const auto& t : def.parts) {
        if (t.custom || t.name.size() < 6 || slot >= 4) continue;
        const std::string end = t.name.substr(t.name.size() - 5);
        if (end != " Tyre" && end != " Tire") continue;
        const std::string pre = t.name.substr(0, t.name.size() - 5);
        const bool has = std::any_of(def.parts.begin(), def.parts.end(), [&](const PartDef& o) {
            return o.name.find(pre + " Whitewall") == 0;
        });
        const int id = kBikeWhitewallId0 + slot++;
        if (has || def.part(id)) continue;
        PartDef d = t;
        d.id = id;
        d.name = pre + " Whitewall Tire";
        d.custom = true;
        d.kit = true;
        d.mesh = "^" + pre + " Whitewall Auto";
        d.cost_min = float(int(t.cost_min * 2.0f));
        d.cost_max = float(int(t.cost_max * 1.8f));
        d.stripe = "wide";
        d.stands_for = {t.id};  // what needs the tire (the wheel's rules) takes this one too
        d.about = "";
        added.push_back(std::move(d));
    }
    for (auto& d : added) def.parts.push_back(std::move(d));
}

// W3: campers get whitewall wheels with chrome dog-dish caps: each stock "<Side> Wheel(s)" gets a
// "<Side> Whitewall Wheel(s)" that swaps with it, drawn as that wheel with a white ring and a chrome cap on each wheel.
void add_camper_whitewalls(CarDef& def) {
    if (def.kind_id != "camper" || def.wheels.empty()) return;
    std::vector<PartDef> added;
    int slot = 0;
    uint64_t used = 0;
    for (const auto& p : def.parts) used |= p.mutex;
    for (auto& w : def.parts) {
        if (w.custom || slot >= 4) continue;
        const bool one = w.name.size() > 6 && w.name.compare(w.name.size() - 6, 6, " Wheel") == 0;
        const bool two = w.name.size() > 7 && w.name.compare(w.name.size() - 7, 7, " Wheels") == 0;
        if ((!one && !two) || w.name.find("Steering") != std::string::npos) continue;
        if (!std::any_of(def.wheels.begin(), def.wheels.end(), [&](const WheelPoint& p) { return p.node == w.mesh; })) continue;
        const int id = kCamperWhitewallId0 + slot++;
        if (def.part(id)) continue;
        if (w.mutex == 0) {  // RVs' wheels share no bit with anything: give the stock and winter pair one of their own
            uint64_t bit = 0;
            for (int b = 0; b < 64 && !bit; ++b)
                if (!(used & (uint64_t(1) << b))) bit = uint64_t(1) << b;
            if (!bit) continue;
            used |= bit;
            w.mutex = bit;
        }
        PartDef d = w;
        d.id = id;
        d.name = w.name.substr(0, w.name.rfind(' ')) + " Whitewall" + (two ? " Wheels" : " Wheel");
        d.custom = true;
        d.kit = true;
        d.mesh = w.mesh + " Whitewall Auto";
        d.cost_min = float(int(w.cost_min * 1.6f));
        d.cost_max = float(int(w.cost_max * 1.6f));
        d.stripe = "wide";
        d.stands_for = {w.id};
        d.about = "Wide whitewalls with chrome dog-dish caps.";
        added.push_back(std::move(d));
    }
    for (auto& d : added) def.parts.push_back(std::move(d));
}

}  // namespace


// ---- winter (Fett 2026-12-14, B4 follow-up): block heaters on engines, winter wheels on semis and RVs

namespace {

bool word_block(const std::string& name) {  // "Engine Block", "V8 Block", "4 Cyl. Block": the word block on its own
    std::string low = name;
    for (auto& ch : low) ch = char(std::tolower(static_cast<unsigned char>(ch)));
    for (size_t at = low.find("block"); at != std::string::npos; at = low.find("block", at + 1)) {
        const bool a = at == 0 || !std::isalpha(static_cast<unsigned char>(low[at - 1]));
        const bool b = at + 5 >= low.size() || !std::isalpha(static_cast<unsigned char>(low[at + 5]));
        if (a && b) return true;
    }
    return false;
}

}  // namespace

const PartDef* engine_block(const CarDef& def) {
    for (const auto& p : def.parts)
        if (!p.custom && p.region == Region::engine && word_block(p.name) && p.name.find("Heater") == std::string::npos) return &p;
    return nullptr;
}

bool block_heater_kind(const CarDef& def, const AssetPack* pack) {
    const std::string& k = def.kind_id;
    if (k == "rig" || k == "rv" || k == "tractor") return true;
    if (def.kind != VehicleKind::car || k != "car") return false;  // bikes, karts, ATVs: no
    const std::string c = def.cls.empty() ? listed_class(pack, def.folder) : def.cls;
    return c != "race";
}

namespace {

// Where the heater goes: the outermost point of the block's side, low and toward the middle (a core plug), and the
// end of the block toward the radiator (the cord runs that way to hang out by the grille). Cached per vehicle.
struct HeaterSpot { bool ok = false, clear = false; Vec3 at{}; float side = -1, front_x = 0, low_y = 0; };

HeaterSpot heater_spot(const AssetPack& pack, const CarDef& def, const PartDef& block) {
    static std::map<std::string, HeaterSpot> cache;
    const std::string key = std::to_string(reinterpret_cast<uintptr_t>(&pack)) + "|" + def.folder + "|" + block.mesh;
    if (auto it = cache.find(key); it != cache.end()) return it->second;
    HeaterSpot h;
    Model m;
    if (!def.folder.empty() && load_model_geometry(pack, "cars/" + def.folder + "/" + def.folder + ".gltf", m)) {
        auto box_of = [&](const std::string& node, Vec3& lo, Vec3& hi) {
            lo = {1e30f, 1e30f, 1e30f};
            hi = {-1e30f, -1e30f, -1e30f};
            for (const auto& d : m.parts)
                if (d.node == node)
                    for (uint32_t k = d.first; k < d.first + d.count && k < m.vertices.size(); ++k) grow_box(lo, hi, m.vertices[k]);
            return lo.x <= hi.x;
        };
        Vec3 lo, hi;
        if (box_of(block.mesh, lo, hi)) {
            const float hy = hi.y - lo.y, lx = hi.x - lo.x;
            // Points over the surfaces of every engine-tab part near the block (the block too), a few per unit, so
            // big low-poly faces count. A spot on the block's side is good when nothing sits in front of it (the
            // headers, a manifold, the starter): the player sees it on the Engine tab and can click it.
            // An aftermarket part (headers, a turbo) counts too, so the heater stays in view once it is fitted; on a
            // small block where no spot is clear of those, a spot clear of the stock parts will do (the add-on comes
            // off first, like any part in front of another).
            std::vector<std::string> engine_nodes;
            std::vector<bool> engine_addon;
            for (const auto& p : def.parts)
                if (p.region == Region::engine && p.mesh != block.mesh) {
                    engine_nodes.push_back(p.mesh);
                    engine_addon.push_back(p.custom);
                }
            struct Sample { Vec3 at; float nz; bool block; bool addon = false; };
            std::vector<Sample> pts;
            const float reach = 12.0f;
            for (const auto& d : m.parts) {
                const bool is_block = d.node == block.mesh;
                const auto en = std::find(engine_nodes.begin(), engine_nodes.end(), d.node);
                if (!is_block && en == engine_nodes.end()) continue;
                const bool addon = !is_block && engine_addon[size_t(en - engine_nodes.begin())];
                for (uint32_t k = d.first; k + 2 < d.first + d.count && k + 2 < m.vertices.size(); k += 3) {
                    const float* a = m.vertices[k].pos;
                    const float* b = m.vertices[k + 1].pos;
                    const float* c = m.vertices[k + 2].pos;
                    const float tx0 = std::min({a[0], b[0], c[0]}), tx1 = std::max({a[0], b[0], c[0]});
                    const float ty0 = std::min({a[1], b[1], c[1]}), ty1 = std::max({a[1], b[1], c[1]});
                    const float tz0 = std::min({a[2], b[2], c[2]}), tz1 = std::max({a[2], b[2], c[2]});
                    if (tx1 < lo.x || tx0 > hi.x || ty1 < lo.y || ty0 > hi.y || tz1 < lo.z - reach || tz0 > hi.z + reach) continue;
                    const Vec3 A{a[0], a[1], a[2]}, B{b[0], b[1], b[2]}, C{c[0], c[1], c[2]};
                    const Vec3 nrm = normalize(cross(B - A, C - A));
                    const float edge = std::max({length(B - A), length(C - B), length(A - C)});
                    const int n = std::clamp(int(std::ceil(edge / 1.2f)), 1, 60);
                    for (int i = 0; i <= n; ++i)
                        for (int j = 0; i + j <= n; ++j) {
                            const float u = float(i) / n, w = float(j) / n;
                            pts.push_back({A * (1 - u - w) + B * u + C * w, nrm.z, is_block, addon});
                        }
                }
            }
            // blockers by 2-unit cells in x, y
            constexpr float kCell = 2.0f;
            std::map<std::pair<int, int>, std::vector<std::pair<float, bool>>> cells;  // z of every sample in the cell, add-on
            for (const auto& q : pts) cells[{int(std::floor(q.at.x / kCell)), int(std::floor(q.at.y / kCell))}].push_back({q.at.z, q.addon});
            bool stock_only = false;
            auto clear = [&](const Vec3& at, float side) {  // nothing in front of it within the heater's width
                const int cx = int(std::floor(at.x / kCell)), cy = int(std::floor(at.y / kCell));
                for (int ix = cx - 1; ix <= cx + 1; ++ix)
                    for (int iy = cy - 1; iy <= cy + 1; ++iy) {
                        auto it = cells.find({ix, iy});
                        if (it == cells.end()) continue;
                        for (const auto& [z, addon] : it->second) {
                            if (addon && stock_only) continue;
                            const float ahead = (z - at.z) * side;
                            if (ahead > 0.3f && ahead < reach) return false;
                        }
                    }
                return true;
            };
            float best = 1e30f;
            for (int pass = 0; pass < 2 && !h.ok; ++pass) {
              stock_only = pass == 1;
              for (const auto& q : pts) {
                if (!q.block || std::fabs(q.nz) < 0.5f) continue;  // the block's sides (facing out in z)
                const float side = q.nz < 0 ? -1.0f : 1.0f;
                const float fx = (q.at.x - lo.x) / lx, fy = (q.at.y - lo.y) / hy;
                if (fx < 0.15f || fx > 0.85f || fy < 0.08f || fy > 0.75f) continue;
                if ((q.at.z - (side < 0 ? lo.z : hi.z)) * side < -0.25f * (hi.z - lo.z)) continue;  // an outer side
                if (!clear(q.at, side)) continue;
                // in the middle of the block's length, a third of the way up, the driver's side (-z) a little first
                const float score = std::fabs(fx - 0.5f) + std::fabs(fy - 0.35f) + (side < 0 ? 0 : 0.05f);
                if (score < best) { best = score; h.at = q.at; h.side = side; h.ok = h.clear = true; }
              }
            }
            if (!h.ok) {  // nothing clear: the lowest outer point of the -z side (as before)
                float lz = 1e30f;
                for (const auto& q : pts) {
                    if (!q.block) continue;
                    const float fx = (q.at.x - lo.x) / lx, fy = (q.at.y - lo.y) / hy;
                    if (fx < 0.2f || fx > 0.8f || fy < 0.2f || fy > 0.6f) continue;
                    if (q.at.z < lz) { lz = q.at.z; h.at = q.at; h.side = -1; h.ok = true; }
                }
            }
            h.low_y = lo.y;
            h.front_x = lo.x;  // front-engined vehicles face -x
            for (const auto& p : def.parts) {
                if (p.custom || p.name.find("Radiator") == std::string::npos) continue;
                Vec3 rlo, rhi;
                if (box_of(p.mesh, rlo, rhi)) h.front_x = (rlo.x + rhi.x) * 0.5f > (lo.x + hi.x) * 0.5f ? hi.x : lo.x;
                break;
            }
        }
    }
    cache[key] = h;
    return h;
}

constexpr float kHeaterBody = 1.5f, kHeaterHead = 1.9f, kHeaterOut = 2.2f, kHeaterHeadOut = 2.9f;

void heater_bolts(const HeaterSpot& h, std::vector<std::array<float, 3>>& out) {
    const float z = h.at.z + h.side * kHeaterHeadOut;
    out = {{h.at.x, h.at.y + 1.1f, z}, {h.at.x, h.at.y - 1.1f, z}};
}

void build_heater(const HeaterSpot& h, std::vector<Piece>& out) {
    Piece body{{}, {0.42f, 0.43f, 0.45f, 1}}, cord{{}, {0.06f, 0.06f, 0.065f, 1}}, plug{{}, {0.92f, 0.45f, 0.08f, 1}};
    const Vec3 a = h.at;
    const float s = h.side;
    body.mesh.ztube(a.x, a.y, a.z + s * 0.4f * -1.0f, a.z + s * kHeaterOut, kHeaterBody, 12);  // a little into the block
    body.mesh.ztube(a.x, a.y, a.z + s * kHeaterOut, a.z + s * kHeaterHeadOut, kHeaterHead, 6);  // hex head
    // the cord: out of the head, along the block to its front end, then down to the plug
    const float cz = a.z + s * (kHeaterHeadOut + 0.5f), w = 0.3f;
    cord.mesh.box({a.x - w, a.y - w, std::min(a.z + s * kHeaterHeadOut, cz) - w}, {a.x + w, a.y + w, std::max(a.z + s * kHeaterHeadOut, cz) + w});
    const float fx = h.front_x + (h.front_x < a.x ? -3.0f : 3.0f);
    cord.mesh.box({std::min(a.x, fx) - w, a.y - w, cz - w}, {std::max(a.x, fx) + w, a.y + w, cz + w});
    const float py = std::min(a.y - 2.0f, h.low_y + 3.0f);
    cord.mesh.box({fx - w, py, cz - w}, {fx + w, a.y + w, cz + w});
    plug.mesh.box({fx - 0.8f, py - 2.6f, cz - 0.8f}, {fx + 0.8f, py, cz + 0.8f});
    out.push_back(std::move(body));
    out.push_back(std::move(cord));
    out.push_back(std::move(plug));
}

void add_block_heater(const AssetPack& pack, CarDef& def) {
    if (def.part(kBlockHeaterId) || !block_heater_kind(def, &pack) || (def.kind_id == "car" && !has_kit(def))) return;  // a car: with its parts kit (a player's plain copy has none)
    const PartDef* block = engine_block(def);
    if (!block) return;
    const HeaterSpot h = heater_spot(pack, def, *block);
    if (!h.ok) return;
    PartDef d;
    d.id = kBlockHeaterId;
    d.name = "Block Heater";
    d.custom = true;
    d.kit = true;
    d.region = Region::engine;
    d.mesh = "^block_heater";
    const bool big = def.kind_id == "rig" || def.kind_id == "tractor" || def.kind_id == "rv";
    d.cost_min = big ? 90.0f : 55.0f;
    d.cost_max = big ? 160.0f : 110.0f;
    d.attach_dep = {block->id};
    heater_bolts(h, d.bolts);
    d.about = "Plugs into the wall overnight and keeps the engine warm, so it starts on the coldest morning.";
    const int bid = block->id;
    def.parts.push_back(std::move(d));
    for (auto& b : def.parts)  // out of the block before the block comes out
        if (b.id == bid) b.remove_dep.push_back(kBlockHeaterId);
}

// Semis' drive wheels and RVs' wheels: "<Pos> Winter Wheel(s)" that swap with the stock ones, drawn as the stock wheel
// with a snow tire over each of its tires. Ids 1150 + 10 * slot + 9 (rigs and RVs have no kit tires on those ids).
void add_winter_wheels(CarDef& def) {
    const bool rig = def.kind_id == "rig";
    if ((!rig && def.kind_id != "rv") || def.wheels.empty() || !has_kit(def)) return;
    std::vector<PartDef> added;
    int slot = 0;
    uint64_t used = 0;
    for (const auto& p : def.parts) used |= p.mutex;
    for (auto& w : def.parts) {
        if (w.custom || slot >= 4) continue;
        const bool one = w.name.size() > 6 && w.name.compare(w.name.size() - 6, 6, " Wheel") == 0;
        const bool two = w.name.size() > 7 && w.name.compare(w.name.size() - 7, 7, " Wheels") == 0;
        if ((!one && !two) || w.name.find("Steering") != std::string::npos || w.name.find("Fifth") != std::string::npos) continue;
        if (rig && w.name.find("Drive") == std::string::npos) continue;  // semis: the drive tires, where the grip is
        if (!std::any_of(def.wheels.begin(), def.wheels.end(), [&](const WheelPoint& p) { return p.node == w.mesh; })) continue;
        const int id = kTyreTypeId0 + 10 * slot++ + kWinterTyreK;
        if (def.part(id)) continue;
        if (w.mutex == 0) {  // RVs' wheels share no bit with anything: give the stock and winter pair one of their own
            uint64_t bit = 0;
            for (int b = 0; b < 64 && !bit; ++b)
                if (!(used & (uint64_t(1) << b))) bit = uint64_t(1) << b;
            if (!bit) continue;
            used |= bit;
            w.mutex = bit;
        }
        PartDef d = w;
        d.id = id;
        d.name = w.name.substr(0, w.name.rfind(' ')) + " Winter" + (two ? " Wheels" : " Wheel");
        d.custom = true;
        d.kit = true;
        d.mesh = w.mesh + " Winter Auto";
        d.cost_min = float(int(w.cost_min * 1.4f));
        d.cost_max = float(int(w.cost_max * 1.4f));
        d.stands_for = {w.id};
        d.about = "Deep, siped snow tread for winter roads.";
        added.push_back(std::move(d));
        for (auto& o : def.parts)  // what waits for the stock wheel to come off waits for this one too
            if (std::find(o.remove_dep.begin(), o.remove_dep.end(), w.id) != o.remove_dep.end()) o.remove_dep.push_back(id);
    }
    for (auto& d : added) def.parts.push_back(std::move(d));
}

bool winter_wheel_part(const CarDef& def, const PartDef& p) {
    return (def.kind_id == "rig" || def.kind_id == "rv") && p.id >= kTyreTypeId0 && p.id < kTyreTypeId0 + 40 &&
           (p.id - kTyreTypeId0) % 10 == kWinterTyreK && !p.stands_for.empty();
}

}  // namespace

bool block_heater_in_view(const AssetPack& pack, const CarDef& def) {
    const PartDef* block = engine_block(def);
    return block && heater_spot(pack, def, *block).clear;
}

void add_auto_parts(const AssetPack& pack, CarDef& def) {
    for (auto& p : def.parts)  // the shocks-only truck kit (kit file or a made car's own) isn't a lift
        if (p.custom && p.name == "Lift Kit" && p.stance_step.empty()) p.name = "Lift Shocks";
    add_stance_kits(pack, def);
    add_tyre_types(pack, def);
    add_bike_whitewalls(pack, def);
    add_camper_whitewalls(def);
    add_winter_wheels(def);
    add_block_heater(pack, def);
}

void add_auto_meshes(const AssetPack& pack, const CarDef& def, Model& model) {
    auto push = [&](const std::string& node, std::vector<Piece>& pieces, bool rubber) {
        for (auto& pc : pieces) {
            DrawPart d;
            d.node = node;
            d.first = uint32_t(model.vertices.size());
            d.count = uint32_t(pc.mesh.v.size());
            std::copy(std::begin(pc.color), std::end(pc.color), std::begin(d.color));
            d.open_state = true;  // aftermarket: drawn only when fitted
            d.rubber = rubber && pc.color[0] < 0.2f;
            for (const auto& v : pc.mesh.v) grow_box(model.min, model.max, v);
            model.vertices.insert(model.vertices.end(), pc.mesh.v.begin(), pc.mesh.v.end());
            model.parts.push_back(d);
        }
    };
    for (const auto& p : def.parts) {  // the extra tire types: sized from the kit's own whitewall at that wheel
        const TyreType* ty = tyre_type_of(p);
        if (!ty) continue;
        if (std::any_of(model.parts.begin(), model.parts.end(), [&](const DrawPart& d) { return d.node == p.mesh; })) continue;
        const PartDef* t = def.part(1105 + 10 * ((p.id - kTyreTypeId0) / 10));  // the kit's whitewall at that wheel
        if (!t) continue;
        Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
        for (const auto& d : model.parts)
            if (d.node == t->mesh)
                for (uint32_t k = d.first; k < d.first + d.count && k < model.vertices.size(); ++k)
                    grow_box(lo, hi, model.vertices[k]);
        if (lo.x > hi.x) continue;
        const Vec3 c = (lo + hi) * 0.5f;
        const float side = c.z < (model.min.z + model.max.z) * 0.5f ? -1.0f : 1.0f;
        std::vector<Piece> pieces;
        build_tyre(*ty, c, (hi.y - lo.y) * 0.5f, hi.z - lo.z, side, pieces);
        push(p.mesh, pieces, true);
    }
    for (const auto& p : def.parts) {  // big rims: the small rim's mesh, grown out from the hub, face over the tire
        if (!big_rim_of(p) || p.stands_for.empty()) continue;
        if (std::any_of(model.parts.begin(), model.parts.end(), [&](const DrawPart& d) { return d.node == p.mesh; })) continue;
        const PartDef* r = def.part(p.stands_for.back());
        if (!r) continue;
        Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
        for (const auto& d : model.parts)
            if (d.node == r->mesh)
                for (uint32_t k = d.first; k < d.first + d.count && k < model.vertices.size(); ++k) grow_box(lo, hi, model.vertices[k]);
        if (lo.x > hi.x) continue;
        // the tire at that wheel (the kit's whitewall), for where its outer wall is
        Vec3 tlo = lo, thi = hi;
        const std::string tyre_node = "^" + r->mesh.substr(1, 2) + "tyre_whitewall";
        for (const auto& d : model.parts)
            if (d.node == tyre_node)
                for (uint32_t k = d.first; k < d.first + d.count && k < model.vertices.size(); ++k) grow_box(tlo, thi, model.vertices[k]);
        const Vec3 c = (lo + hi) * 0.5f;
        const float side = c.z < (model.min.z + model.max.z) * 0.5f ? -1.0f : 1.0f;
        const float rim_out = side > 0 ? hi.z : lo.z, tyre_out = side > 0 ? thi.z : tlo.z;
        const float push = (tyre_out - rim_out) + side * 0.25f;  // face just proud of the tire wall
        const size_t n0 = model.parts.size();
        for (size_t i = 0; i < n0; ++i) {
            const DrawPart src = model.parts[i];
            if (src.node != r->mesh) continue;
            DrawPart d = src;
            d.node = p.mesh;
            d.first = uint32_t(model.vertices.size());
            d.open_state = true;
            for (uint32_t k = src.first; k < src.first + src.count; ++k) {
                Vertex v = model.vertices[k];
                v.pos[0] = c.x + (v.pos[0] - c.x) * kBigRimScale;
                v.pos[1] = c.y + (v.pos[1] - c.y) * kBigRimScale;
                v.pos[2] += push;
                model.vertices.push_back(v);
            }
            model.parts.push_back(d);
        }
    }
    for (const auto& p : def.parts) {  // bike whitewalls: the stock tire's own mesh plus white rings both sides
        if (p.id < kBikeWhitewallId0 || p.id >= kBikeWhitewallId0 + 4 || p.stands_for.empty()) continue;
        if (std::any_of(model.parts.begin(), model.parts.end(), [&](const DrawPart& d) { return d.node == p.mesh; })) continue;
        const PartDef* t = def.part(p.stands_for[0]);
        if (!t) continue;
        Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
        const size_t n0 = model.parts.size();
        for (size_t i = 0; i < n0; ++i) {
            const DrawPart src = model.parts[i];
            if (src.node != t->mesh) continue;
            DrawPart d = src;
            d.node = p.mesh;
            d.first = uint32_t(model.vertices.size());
            d.open_state = true;
            for (uint32_t k = src.first; k < src.first + src.count; ++k) {
                grow_box(lo, hi, model.vertices[k]);
                model.vertices.push_back(model.vertices[k]);
            }
            model.parts.push_back(d);
        }
        if (lo.x > hi.x) continue;
        const Vec3 c = (lo + hi) * 0.5f;
        const float r = (hi.y - lo.y) * 0.5f;
        float wall[2] = {0, 0};  // how far out the tire's wall stands where the white goes, each side
        for (size_t i = n0; i < model.parts.size(); ++i)
            for (uint32_t k = model.parts[i].first; k < model.parts[i].first + model.parts[i].count; ++k) {
                const Vertex& v = model.vertices[k];
                const float dx = v.pos[0] - c.x, dy = v.pos[1] - c.y, rr = std::sqrt(dx * dx + dy * dy);
                if (rr < 0.6f * r || rr > 0.88f * r) continue;
                const float dz = v.pos[2] - c.z;
                float& wl = wall[dz < 0 ? 0 : 1];
                wl = std::max(wl, std::fabs(dz));
            }
        std::vector<Piece> rings;
        for (float side : {-1.0f, 1.0f}) {
            Piece pc{{}, {0.93f, 0.92f, 0.88f, 1}};
            const float out = wall[side < 0 ? 0 : 1];
            if (out <= 0) continue;
            const float z = c.z + side * (out + 0.1f);
            const int segs = 36;
            for (int s2 = 0; s2 < segs; ++s2) {
                const float a0 = 6.2831853f * float(s2) / segs, a1 = 6.2831853f * float(s2 + 1) / segs;
                const Vec3 p00{c.x + std::cos(a0) * 0.64f * r, c.y + std::sin(a0) * 0.64f * r, z},
                    p01{c.x + std::cos(a0) * 0.84f * r, c.y + std::sin(a0) * 0.84f * r, z},
                    p10{c.x + std::cos(a1) * 0.64f * r, c.y + std::sin(a1) * 0.64f * r, z},
                    p11{c.x + std::cos(a1) * 0.84f * r, c.y + std::sin(a1) * 0.84f * r, z};
                if (side > 0) pc.mesh.quad(p00, p10, p11, p01);
                else pc.mesh.quad(p00, p01, p11, p10);
            }
            rings.push_back(std::move(pc));
        }
        push(p.mesh, rings, false);
    }
    for (const auto& p : def.parts) {  // camper whitewalls: the stock wheel plus a white ring and a chrome cap per wheel
        if (p.id < kCamperWhitewallId0 || p.id >= kCamperWhitewallId0 + 4 || p.stands_for.empty()) continue;
        if (std::any_of(model.parts.begin(), model.parts.end(), [&](const DrawPart& d) { return d.node == p.mesh; })) continue;
        const PartDef* w = def.part(p.stands_for[0]);
        if (!w) continue;
        const size_t n0 = model.parts.size();
        for (size_t i = 0; i < n0; ++i) {
            const DrawPart src = model.parts[i];
            if (src.node != w->mesh) continue;
            DrawPart d = src;
            d.node = p.mesh;
            d.first = uint32_t(model.vertices.size());
            d.open_state = true;
            for (uint32_t k = src.first; k < src.first + src.count; ++k) model.vertices.push_back(model.vertices[k]);
            model.parts.push_back(d);
        }
        const float mid_z = (model.min.z + model.max.z) * 0.5f;
        std::vector<Piece> pieces;
        Piece white{{}, {0.93f, 0.92f, 0.88f, 1}}, chrome{{}, {0.86f, 0.86f, 0.9f, 1}};
        for (const auto& wp : def.wheels) {
            if (wp.node != w->mesh) continue;
            const Vec3 c{wp.at[0], wp.at[1], wp.at[2]};
            const float r = wp.radius, side = c.z < mid_z ? -1.0f : 1.0f;
            float out = 0, cap = 0;  // the outer wall where the white goes, and the rim face for the cap
            for (size_t i = n0; i < model.parts.size(); ++i)
                for (uint32_t k = model.parts[i].first; k < model.parts[i].first + model.parts[i].count; ++k) {
                    const float* v = model.vertices[k].pos;
                    const float dx = v[0] - c.x, dy = v[1] - c.y, rr = std::sqrt(dx * dx + dy * dy);
                    if (rr > 1.05f * r || (v[2] - c.z) * side <= 0) continue;
                    const float dz = (v[2] - c.z) * side;
                    if (rr >= 0.6f * r && rr <= 0.9f * r) out = std::max(out, dz);
                    if (rr < 0.5f * r) cap = std::max(cap, dz);
                }
            if (out <= 0) continue;
            auto ring = [&](Piece& pc, float r0, float r1, float z) {
                const int segs = 32;
                for (int s2 = 0; s2 < segs; ++s2) {
                    const float a0 = 6.2831853f * float(s2) / segs, a1 = 6.2831853f * float(s2 + 1) / segs;
                    const Vec3 p00{c.x + std::cos(a0) * r0 * r, c.y + std::sin(a0) * r0 * r, z},
                        p01{c.x + std::cos(a0) * r1 * r, c.y + std::sin(a0) * r1 * r, z},
                        p10{c.x + std::cos(a1) * r0 * r, c.y + std::sin(a1) * r0 * r, z},
                        p11{c.x + std::cos(a1) * r1 * r, c.y + std::sin(a1) * r1 * r, z};
                    if (side > 0) pc.mesh.quad(p00, p10, p11, p01);
                    else pc.mesh.quad(p00, p01, p11, p10);
                }
            };
            ring(white, 0.66f, 0.86f, c.z + side * (out + 0.12f));
            const float cz = c.z + side * (std::max(cap, out * 0.5f) + 0.6f);  // a shallow chrome dome over the hub
            ring(chrome, 0.0f, 0.42f, cz);
            ring(chrome, 0.42f, 0.5f, cz - side * 0.3f);
        }
        if (!white.mesh.v.empty()) { pieces.push_back(std::move(white)); pieces.push_back(std::move(chrome)); }
        push(p.mesh, pieces, false);
    }
    for (const auto& p : def.parts) {  // winter wheels (semis, RVs): the stock wheel, a snow tire drawn over each tire
        if (!winter_wheel_part(def, p)) continue;
        if (std::any_of(model.parts.begin(), model.parts.end(), [&](const DrawPart& d) { return d.node == p.mesh; })) continue;
        const PartDef* w = def.part(p.stands_for[0]);
        if (!w) continue;
        const size_t n0 = model.parts.size();
        for (size_t i = 0; i < n0; ++i) {
            const DrawPart src = model.parts[i];
            if (src.node != w->mesh) continue;
            DrawPart d = src;
            d.node = p.mesh;
            d.first = uint32_t(model.vertices.size());
            d.open_state = true;
            for (uint32_t k = src.first; k < src.first + src.count; ++k) model.vertices.push_back(model.vertices[k]);
            model.parts.push_back(d);
        }
        const float mid_z = (model.min.z + model.max.z) * 0.5f;
        TireSpec spec;
        spec.tread = TireTread::winter;
        std::vector<Piece> pieces;
        for (const auto& wp : def.wheels) {
            if (wp.node != w->mesh) continue;
            const Vec3 c{wp.at[0], wp.at[1], wp.at[2]};
            const float r = wp.radius, side = c.z < mid_z ? -1.0f : 1.0f;
            float z0 = 1e30f, z1 = -1e30f;  // this tire's tread across, from the wheel's own shape near its crown
            for (size_t i = n0; i < model.parts.size(); ++i)
                for (uint32_t k = model.parts[i].first; k < model.parts[i].first + model.parts[i].count; ++k) {
                    const float* v = model.vertices[k].pos;
                    const float dx = v[0] - c.x, dy = v[1] - c.y, rr = std::sqrt(dx * dx + dy * dy);
                    if (rr < 0.9f * r || rr > 1.04f * r || std::fabs(v[2] - c.z) > 0.6f * r) continue;
                    z0 = std::min(z0, v[2]);
                    z1 = std::max(z1, v[2]);
                }
            float width = z1 - z0, cz = (z0 + z1) * 0.5f;
            if (!(width > 0.15f * r) || width > 0.9f * r) { width = 0.55f * r; cz = c.z; }
            for (auto& tp : make_tire(spec, {c.x, c.y, cz}, r * 1.015f, width * 1.03f, side)) {
                Piece pc{{}, {tp.color[0], tp.color[1], tp.color[2], 1}};
                pc.mesh.v = std::move(tp.verts);
                pieces.push_back(std::move(pc));
            }
        }
        push(p.mesh, pieces, true);
    }
    if (const PartDef* bh = def.part(kBlockHeaterId);
        bh && !std::any_of(model.parts.begin(), model.parts.end(), [&](const DrawPart& d) { return d.node == bh->mesh; }))
        if (const PartDef* block = engine_block(def)) {
            const HeaterSpot h = heater_spot(pack, def, *block);
            if (h.ok) {
                std::vector<Piece> pieces;
                build_heater(h, pieces);
                push(bh->mesh, pieces, false);
            }
        }
    std::vector<WheelSpot> spots;
    for (const auto& p : def.parts) {
        if (p.stance_step.empty() || !auto_part_id(p.id)) continue;
        if (std::any_of(model.parts.begin(), model.parts.end(), [&](const DrawPart& d) { return d.node == p.mesh; })) continue;
        if (spots.empty()) spots = wheel_spots(pack, def);
        std::vector<Piece> pieces;
        build_kit(p.stance_step, spots, pieces, nullptr);
        push(p.mesh, pieces, false);
    }
}

int moved_part_id(const CarDef& from, int id, const CarDef& to) {
    const PartDef* a = from.part(id);
    if (!a || !a->custom) return -1;
    if (!a->stance_step.empty()) {  // a class kit: the same step on a vehicle of the same class
        const PartDef* b = to.part(id);
        return b && b->stance_step == a->stance_step && b->lib == a->lib ? id : -1;
    }
    if (a->sizes || !a->stripe.empty() || (id >= 1100 && id <= 1189)) {  // tires and rims: the same kind at that wheel
        const PartDef* b = to.part(id);
        return b && b->name == a->name ? id : -1;
    }
    return -1;
}

}  // namespace gh
