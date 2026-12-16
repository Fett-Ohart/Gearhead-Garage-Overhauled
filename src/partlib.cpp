#include "partlib.h"
#include "kinds.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <set>

#include "editor.h"
#include "u8path.h"

namespace gh {

namespace fs = std::filesystem;

namespace {

std::string lower(std::string s) {
    for (auto& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::vector<std::string> str_list(const nlohmann::json& j, const char* key) {
    std::vector<std::string> out;
    if (j.contains(key) && j[key].is_array())
        for (const auto& v : j[key])
            if (v.is_string()) out.push_back(v.get<std::string>());
    return out;
}

Vec3 vec3(const nlohmann::json& j, const char* key, Vec3 def) {
    if (!j.contains(key) || !j[key].is_array() || j[key].size() != 3) return def;
    for (const auto& v : j[key]) if (!v.is_number()) return def;
    return {j[key][0].get<float>(), j[key][1].get<float>(), j[key][2].get<float>()};
}

nlohmann::json vjson(Vec3 v) { return {v.x, v.y, v.z}; }

const char* tab_name(int region) { return region == 1 ? "engine" : region == 3 ? "running_gear" : "body"; }

}  // namespace

const char* fits_name(Fits f) { return f == Fits::bike ? "bike" : f == Fits::both ? "both" : "car"; }

std::string lib_mesh_name(const LibPart& p) {
    if (!p.mesh.empty()) return p.mesh;
    return std::string(p.region == 1 ? "#" : p.region == 3 ? "^" : "$") + p.id;
}

nlohmann::json lib_part_to_json(const LibPart& p) {
    nlohmann::json j = {{"format", 1}, {"id", p.id}, {"name", p.name}, {"tab", tab_name(p.region)},
                        {"price", {p.cost_min, p.cost_max}}, {"aftermarket", p.aftermarket}, {"fits", fits_name(p.fits)},
                        {"spot", p.spot}, {"size", vjson(p.size)}, {"scale", p.uniform ? "uniform" : "fit"},
                        {"mesh", lib_mesh_name(p)}, {"id_hint", p.id_hint}, {"universal", p.universal},
                        {"special", p.special}, {"swaps", p.swaps}, {"needs", p.needs}, {"blocked_by", p.blocked_by},
                        {"off_first", p.off_first}, {"covers", p.covers}};
    if (!p.kinds.empty()) j["kinds"] = p.kinds;
    if (!p.classes.empty()) j["classes"] = p.classes;
    if (!p.slot.empty()) j["slot"] = p.slot;
    if (!p.clashes.empty()) j["clashes"] = p.clashes;
    if (!p.slot_with.empty()) j["slot_with"] = p.slot_with;
    if (!p.conform.empty()) { j["conform"] = p.conform; j["conform_band"] = p.conform_band; }
    if (!p.anchor.empty()) j["scale"] = p.anchor;
    nlohmann::json bolts = nlohmann::json::array();
    for (const auto& b : p.bolts) bolts.push_back({b[0], b[1], b[2]});
    j["bolts"] = bolts;
    if (!p.from.empty()) j["from"] = p.from;
    if (!p.model.is_null()) j["model"] = p.model;
    if (p.sizes) j["sizes"] = true;
    if (!p.stripe.empty()) j["stripe"] = p.stripe;
    if (!p.stance_step.empty()) j["stance_step"] = p.stance_step;
    if (p.tire.is_object()) j["tire"] = p.tire;
    if (!p.tire_set.empty()) j["tire_set"] = p.tire_set;
    return j;
}

bool lib_part_from_json(const nlohmann::json& j, LibPart& out, std::string& error) {
    if (!j.is_object() || !j.contains("name") || !j["name"].is_string()) { error = "not a library part"; return false; }
    LibPart p;
    p.id = j.value("id", std::string());
    p.name = j["name"].get<std::string>();
    const std::string tab = j.value("tab", std::string("body"));
    p.region = tab == "engine" ? 1 : tab == "running_gear" ? 3 : 2;
    if (j.contains("price") && j["price"].is_array() && j["price"].size() == 2 && j["price"][0].is_number() && j["price"][1].is_number()) {
        p.cost_min = j["price"][0].get<float>();
        p.cost_max = std::max(p.cost_min, j["price"][1].get<float>());
    }
    p.aftermarket = j.value("aftermarket", true);
    const std::string fits = j.value("fits", std::string("car"));
    p.fits = fits == "bike" ? Fits::bike : fits == "both" ? Fits::both : Fits::car;
    p.kinds = str_list(j, "kinds");
    p.spot = j.value("spot", std::string());
    p.size = vec3(j, "size", p.size);
    p.size = {std::max(p.size.x, 0.1f), std::max(p.size.y, 0.1f), std::max(p.size.z, 0.1f)};
    const std::string scale = j.value("scale", std::string("uniform"));
    p.uniform = scale != "fit" && scale != "axles" && scale != "pairs";
    if (scale == "axles" || scale == "pairs" || scale == "wheel" || scale == "spare") p.anchor = scale;
    for (auto& c : str_list(j, "classes")) p.classes.push_back(lower(c));
    if (j.contains("slot") && j["slot"].is_string()) p.slot = j["slot"].get<std::string>();
    p.clashes = str_list(j, "clashes");
    p.slot_with = str_list(j, "slot_with");
    if (j.contains("conform") && j["conform"].is_string()) p.conform = j["conform"].get<std::string>();
    if (p.conform != "top" && p.conform != "side") p.conform.clear();
    if (j.contains("conform_band") && j["conform_band"].is_number()) p.conform_band = std::max(0.0f, j["conform_band"].get<float>());
    p.mesh = j.value("mesh", std::string());
    p.id_hint = j.value("id_hint", -1);
    p.universal = j.value("universal", false);
    p.special = j.value("special", 0);
    p.swaps = str_list(j, "swaps");
    p.needs = str_list(j, "needs");
    p.blocked_by = str_list(j, "blocked_by");
    p.off_first = str_list(j, "off_first");
    p.covers = str_list(j, "covers");
    if (j.contains("bolts") && j["bolts"].is_array())
        for (const auto& b : j["bolts"])
            if (b.is_array() && b.size() == 3 && b[0].is_number() && b[1].is_number() && b[2].is_number() && p.bolts.size() < 32)
                p.bolts.push_back({b[0].get<float>(), b[1].get<float>(), b[2].get<float>()});
    p.from = j.value("from", std::string());
    if (j.contains("model")) p.model = j["model"];
    p.sizes = j.value("sizes", false);
    if (j.contains("stripe") && j["stripe"].is_string()) p.stripe = j["stripe"].get<std::string>();
    if (j.contains("stance_step") && j["stance_step"].is_string()) p.stance_step = j["stance_step"].get<std::string>();
    if (j.contains("tire") && j["tire"].is_object()) p.tire = j["tire"];
    if (j.contains("tire_set") && j["tire_set"].is_string()) p.tire_set = j["tire_set"].get<std::string>();
    if (p.id.empty()) { error = "library part without an id"; return false; }
    out = std::move(p);
    return true;
}

std::vector<LibPart> list_library(const AssetPack& pack, const AssetPack* custom) {
    std::vector<LibPart> out;
    auto scan = [&](const AssetPack& from, const std::string& dir, bool official) {
        std::vector<LibPart> got;
        for (const auto& d : from.list(dir)) {
            const std::string folder = dir + "/" + d + "/";
            if (!from.exists(folder + "part.json")) continue;
            auto j = from.load_json(folder + "part.json");
            LibPart p;
            std::string err;
            if (!j || !lib_part_from_json(*j, p, err)) continue;
            p.official = official;
            p.folder = folder;
            p.id = d;
            got.push_back(std::move(p));
        }
        std::sort(got.begin(), got.end(), [](const LibPart& a, const LibPart& b) { return lower(a.name) < lower(b.name); });
        out.insert(out.end(), got.begin(), got.end());
    };
    scan(pack, "parts/library", true);
    if (custom) scan(*custom, "partlib", false);
    return out;
}

bool load_lib_mesh(const AssetPack& from, const LibPart& p, Model& out, std::string& error, bool upscaled) {
    const std::string rel = p.folder + "part.gltf";
    if (!from.exists(rel)) { error = "no mesh for " + p.name; return false; }
    return load_original_model(from, rel, out, error, upscaled);
}

std::string free_lib_id(const std::string& custom_root, const std::string& name) {
    std::string base;
    for (char c : lower(name)) {
        if (std::isalnum(static_cast<unsigned char>(c))) base += c;
        else if (!base.empty() && base.back() != '_') base += '_';
    }
    while (!base.empty() && base.back() == '_') base.pop_back();
    if (base.empty()) base = "part";
    if (base.size() > 40) base.resize(40);
    std::error_code ec;
    const fs::path dir = u8path(custom_root) / "partlib";
    std::string id = base;
    for (int n = 2; fs::exists(dir / u8path(id), ec); ++n) id = base + "_" + std::to_string(n);
    return id;
}

bool save_lib_part(const std::string& custom_root, LibPart& p, const ImportedModel& mesh, std::string& error) {
    if (p.id.empty()) { error = "the part has no id"; return false; }
    std::error_code ec;
    const fs::path dir = u8path(custom_root) / "partlib" / u8path(p.id);
    fs::create_directories(dir, ec);
    if (ec) { error = "can't make " + u8str(dir) + ": " + ec.message(); return false; }
    for (const auto& e : fs::directory_iterator(dir, ec)) {  // pictures are numbered afresh
        const std::string n = u8str(e.path().filename());
        if (n.rfind("tex", 0) == 0 && n.ends_with(".png")) fs::remove(e.path(), ec);
    }
    ImportedModel m = mesh;
    m.game_units = true;
    const std::string node = lib_mesh_name(p);
    for (auto& im : m.meshes) im.name = node;
    std::map<std::string, Vec3> axes, pivots;  // one node: the pivot stays the part's origin (the spot's middle)
    if (!m.axes.empty()) axes[node] = m.axes.begin()->second;
    pivots[node] = {0, 0, 0};
    m.axes = axes;
    m.pivots = pivots;
    if (m.meshes.empty()) { error = "the part has no shapes"; return false; }
    if (!write_car_model(m, u8str(dir), "part", p.name, error)) return false;
    p.mesh = node;
    p.official = false;
    p.folder = "partlib/" + p.id + "/";
    std::ofstream f(dir / "part.json", std::ios::trunc);
    if (!f) { error = "can't write " + u8str(dir / "part.json"); return false; }
    f << lib_part_to_json(p).dump(1);
    if (!f) { error = "can't write " + u8str(dir / "part.json"); return false; }
    f.close();
    return write_custom_index(custom_root, error);
}

// ---- mount spots

const MountSpot* VehicleMounts::spot(const std::string& name) const {
    for (const auto& s : spots)
        if (s.name == name) return &s;
    return nullptr;
}

const std::vector<std::string>& known_spots() {
    static const std::vector<std::string> names = {
        "radiator", "battery", "engine", "carb", "fuel_pump", "water_pump", "plug_wires", "headers", "hood", "hood_top",
        "roof", "cab_roof", "mirror", "dash", "seats_front", "seats_back", "trunk", "trunk_lid", "trunk_floor", "antenna",
        "windshield_f", "windshield_r", "headlights", "taillights", "bumper_f", "bumper_r", "hitch", "bed", "light_bar",
        "fuel_tank", "side_pipes", "nitrous_lines", "suspension", "exhaust_l", "exhaust_r", "wheel_fl", "wheel_fr",
        "wheel_bl", "wheel_br",
        // bikes (the bike thread fills these in per bike)
        "wheel_f", "wheel_r", "tank", "handlebars", "seat", "fork", "swingarm", "exhaust",
        // measured on the body for class accessories (add_body_spots)
        "hood_center", "hood_rear", "hood_front", "cowl", "front_bar", "chin", "nose", "tail", "tail_low", "deck_rear",
        "rear_window", "roof_top", "roof_front", "roof_rear", "roof_center", "visor", "mirrors", "snorkel", "dash_cam",
        "gauge_pod", "rockers", "wheels", "arches", "under_front", "bed_box", "bed_front", "front_seats", "seat_backs",
        "console", "cabin", "steering", "under_dash", "bike_front", "bike_bars"};
    return names;
}

nlohmann::json mounts_to_json(const VehicleMounts& m) {
    nlohmann::json spots = nlohmann::json::array();
    for (const auto& s : m.spots) {
        nlohmann::json e = {{"name", s.name}, {"pos", vjson(s.pos)}, {"rot", vjson(s.rot)}, {"size", vjson(s.size)}, {"mirror", s.mirror}};
        if (!s.from.empty()) e["from"] = s.from;
        spots.push_back(std::move(e));
    }
    return {{"car", m.car}, {"kind", m.kind}, {"spots", spots}};
}

bool mounts_from_json(const nlohmann::json& j, VehicleMounts& out) {
    if (!j.is_object() || !j.contains("spots") || !j["spots"].is_array()) return false;
    VehicleMounts m;
    m.car = j.value("car", std::string());
    m.kind = j.value("kind", std::string("car"));
    for (const auto& e : j["spots"]) {
        if (!e.is_object() || !e.contains("name") || !e["name"].is_string()) continue;
        MountSpot s;
        s.name = e["name"].get<std::string>();
        s.pos = vec3(e, "pos", {0, 0, 0});
        s.rot = vec3(e, "rot", {0, 0, 0});
        s.size = vec3(e, "size", {1, 1, 1});
        s.size = {std::max(s.size.x, 0.1f), std::max(s.size.y, 0.1f), std::max(s.size.z, 0.1f)};
        s.mirror = e.value("mirror", false);
        s.from = e.value("from", std::string());
        m.spots.push_back(std::move(s));
    }
    out = std::move(m);
    return true;
}

namespace {

struct Box { Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f}; bool ok() const { return lo.x <= hi.x; } };

Box node_box(const Model& m, const std::string& node) {
    Box b;
    for (const auto& p : m.parts) {
        if (node.empty() ? (p.node == "model" || p.node == "Ground" || p.photo_model || p.node.rfind("~", 0) == 0) : p.node != node) continue;
        for (uint32_t i = p.first; i < p.first + p.count; ++i) {
            const auto& v = m.vertices[i];
            b.lo = {std::min(b.lo.x, v.pos[0]), std::min(b.lo.y, v.pos[1]), std::min(b.lo.z, v.pos[2])};
            b.hi = {std::max(b.hi.x, v.pos[0]), std::max(b.hi.y, v.pos[1]), std::max(b.hi.z, v.pos[2])};
        }
    }
    return b;
}

std::string part_mesh(const CarDef& def, std::initializer_list<const char*> names) {
    for (const char* n : names)
        for (const auto& p : def.parts) {
            std::string nm = lower(p.name);
            while (!nm.empty() && nm.back() == ' ') nm.pop_back();
            if (nm == n && !p.mesh.empty() && !p.custom) return p.mesh;
        }
    return {};
}

Box anchor_box(const Model& m, const CarDef& def, const std::string& a) {
    if (a == "car") return node_box(m, "");
    std::string mesh;
    if (a == "block") {
        for (const auto& p : def.parts)
            if (p.region == Region::engine && lower(p.name).find("block") != std::string::npos && !p.mesh.empty()) { mesh = p.mesh; break; }
    } else if (a == "carb") {
        mesh = part_mesh(def, {"carb"});
        if (mesh.empty()) return anchor_box(m, def, "block");
    } else if (a == "hood") mesh = part_mesh(def, {"hood"});
    else if (a == "trunk") mesh = part_mesh(def, {"trunk", "flatbed", "bed", "hatchback"});
    else if (a == "roof") mesh = part_mesh(def, {"cab roof", "roof"});
    else if (a == "fwindow") mesh = part_mesh(def, {"front windshield"});
    else if (a == "bwindow") mesh = part_mesh(def, {"back windshield", "rear windshield"});
    else if (a.rfind("wheel_", 0) == 0 && a.size() == 8) {
        const std::string s = a.substr(6);
        const std::string side = std::string(s[0] == 'f' ? "front" : "back") + (s[1] == 'l' ? " left" : " right");
        const std::string w = side + " wheel", ws = side + " wheels";
        mesh = part_mesh(def, {w.c_str(), ws.c_str()});
        if (mesh.empty())  // named the other way round ("Left Front Wheel", "Right Rear Wheel": the code-made cars)
            if (const PartDef* p = def.part(find_role(def, w)); p && !p->custom) mesh = p->mesh;
        if (mesh.empty()) mesh = "^" + s + "wheel";
    } else if (a == "exhaust_l" || a == "exhaust_r") {
        const bool l = a.back() == 'l';
        mesh = part_mesh(def, {l ? "left exhaust" : "right exhaust", l ? "left muffler" : "right muffler"});
        if (mesh.empty()) mesh = l ? "^lmuffler" : "^rmuffler";
    }
    if (mesh.empty()) return {};
    return node_box(m, mesh);
}

MountSpot spot_from_box(const std::string& name, const Box& b, const std::string& from) {
    MountSpot s;
    s.name = name;
    s.pos = (b.lo + b.hi) * 0.5f;
    s.size = {std::max(b.hi.x - b.lo.x, 0.5f), std::max(b.hi.y - b.lo.y, 0.5f), std::max(b.hi.z - b.lo.z, 0.5f)};
    s.from = from;
    return s;
}

}  // namespace

VehicleMounts guess_mounts(const Model& model, const CarDef& def, const nlohmann::json& recipe) {
    VehicleMounts m;
    m.car = def.folder;
    static const std::pair<const char*, const char*> node_spots[] = {
        {"wheel_fl", "wheel_fl"}, {"wheel_fr", "wheel_fr"}, {"wheel_bl", "wheel_bl"}, {"wheel_br", "wheel_br"},
        {"exhaust_l", "exhaust_l"}, {"exhaust_r", "exhaust_r"}, {"hood", "hood"}, {"trunk", "trunk"},
        {"engine", "block"}, {"cab_roof", "roof"}};
    for (const auto& [spot, anchor] : node_spots)
        if (Box b = anchor_box(model, def, anchor); b.ok()) m.spots.push_back(spot_from_box(spot, b, "node"));
    // A car built facing +x (front wheels at +x, left at +z: cars made by MAKE CAR before it turned them to face -x
    // like the official cars) is an official car turned half round: its spots turn with it (a left tire's outer face
    // still faces out) and the recipe's places inside an anchor are turned too.
    const MountSpot* fl = m.spot("wheel_fl");
    const MountSpot* bl = m.spot("wheel_bl");
    const bool turned = fl && bl && fl->pos.x > bl->pos.x;
    if (recipe.is_object() && recipe.contains("spots") && recipe["spots"].is_object())
        for (const auto& [name, r] : recipe["spots"].items()) {
            if (!r.is_object() || m.spot(name)) continue;
            const Box a = anchor_box(model, def, r.value("anchor", std::string("car")));
            if (!a.ok()) continue;
            Vec3 rp = vec3(r, "rel_pos", {0.5f, 0.5f, 0.5f});
            const Vec3 rs = vec3(r, "rel_size", {0.1f, 0.1f, 0.1f});
            if (turned) rp = {1 - rp.x, rp.y, 1 - rp.z};
            const Vec3 sz = a.hi - a.lo;
            MountSpot s;
            s.name = name;
            s.pos = {a.lo.x + rp.x * sz.x, a.lo.y + rp.y * sz.y, a.lo.z + rp.z * sz.z};
            s.size = {std::max(rs.x * sz.x, 0.5f), std::max(rs.y * sz.y, 0.5f), std::max(rs.z * sz.z, 0.5f)};
            s.from = "guess by " + r.value("anchor", std::string("car"));
            m.spots.push_back(std::move(s));
        }
    if (turned)
        for (auto& s : m.spots) s.rot = {0, 180, 0};
    return m;
}

// A grid of heights over two axes (cell units), empty cells NaN.
struct BodyGrid {
    float lo0 = 0, lo1 = 0, cell = 2;
    int n0 = 0, n1 = 0;
    std::vector<float> v;
    void init(float a0, float a1, float b0, float b1, float c) {
        cell = c;
        lo0 = a0; lo1 = b0;
        n0 = std::max(1, int(std::ceil((a1 - a0) / c)) + 1);
        n1 = std::max(1, int(std::ceil((b1 - b0) / c)) + 1);
        v.assign(size_t(n0) * size_t(n1), std::numeric_limits<float>::quiet_NaN());
    }
    int i0(float a) const { return int(std::floor((a - lo0) / cell + 0.5f)); }
    int i1(float b) const { return int(std::floor((b - lo1) / cell + 0.5f)); }
    void put(float a, float b, float val, bool keep_max) {
        const int i = i0(a), k = i1(b);
        if (i < 0 || k < 0 || i >= n0 || k >= n1) return;
        float& c = v[size_t(i) * size_t(n1) + size_t(k)];
        if (std::isnan(c) || (keep_max ? val > c : val < c)) c = val;
    }
    float at(float a, float b) const {
        const int i = i0(a), k = i1(b);
        if (i < 0 || k < 0 || i >= n0 || k >= n1) return std::numeric_limits<float>::quiet_NaN();
        return v[size_t(i) * size_t(n1) + size_t(k)];
    }
    // the nearest filled cell within r cells (rings outward), NaN if none
    float near(float a, float b, int r = 2) const {
        const float c = at(a, b);
        if (!std::isnan(c)) return c;
        for (int d = 1; d <= r; ++d)
            for (int x = -d; x <= d; ++x)
                for (int y = -d; y <= d; ++y) {
                    if (std::max(std::abs(x), std::abs(y)) != d) continue;
                    const float q = at(a + x * cell, b + y * cell);
                    if (!std::isnan(q)) return q;
                }
        return std::numeric_limits<float>::quiet_NaN();
    }
};

// The stock body seen from outside, in the vehicle's canonical frame (front toward -x, left toward -z: a vehicle
// built facing +x, like the bikes, is turned half round first).
struct BodyScan {
    bool flip = false;
    Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    BodyGrid top, bottom;    // over (x, z): highest / lowest y
    BodyGrid left, right;    // over (x, y): smallest / largest z
    BodyGrid front, back;    // over (y, z): smallest / largest x
    Vec3 canon(Vec3 p) const { return flip ? Vec3{-p.x, p.y, -p.z} : p; }
};

namespace {

bool body_skip(const std::string& name) {
    static const char* words[] = {"seat", "steering", "dash", "curtain", "mirror", "antenna", "dice", "wheel", "tire",
                                  "tyre", "flap",  // american-spelling: keep (old part names)
                                  "interior", "bunk", "cabinet", "table", "sink", "stove", "fridge",
                                  "dinette", "kitchen", "bathroom", "floor", "inside", "furnace", "heater", "icebox"};
    std::string n = lower(name);
    while (!n.empty() && n.back() == ' ') n.pop_back();
    for (const char* w : words)
        if (n.find(w) != std::string::npos) return true;
    return n == "bed" || n == "rear bed";
}

struct PBox { Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f}; bool ok() const { return lo.x <= hi.x; }
              Vec3 c() const { return (lo + hi) * 0.5f; } Vec3 s() const { return hi - lo; } };

// The box of the first stock part with one of these names (lower case, exact), canonical.
PBox stock_box(const Model& m, const CarDef& def, const BodyScan& b, std::initializer_list<const char*> names,
               bool any = false) {
    PBox out;
    for (const char* n : names)
        for (const auto& p : def.parts) {
            if (p.mesh.empty() || (p.custom && !any)) continue;
            std::string nm = lower(p.name);
            while (!nm.empty() && nm.back() == ' ') nm.pop_back();
            if (nm != n) continue;
            for (const auto& dp : m.parts) {
                if (dp.node != p.mesh || dp.open_state) continue;
                for (uint32_t i = dp.first; i < dp.first + dp.count; ++i) {
                    const Vec3 q = b.canon({m.vertices[i].pos[0], m.vertices[i].pos[1], m.vertices[i].pos[2]});
                    out.lo = {std::min(out.lo.x, q.x), std::min(out.lo.y, q.y), std::min(out.lo.z, q.z)};
                    out.hi = {std::max(out.hi.x, q.x), std::max(out.hi.y, q.y), std::max(out.hi.z, q.z)};
                }
            }
            if (out.ok()) return out;
        }
    return out;
}

void scan_body(const Model& m, const CarDef& def, BodyScan& b) {
    // the fixed body (nodes no part owns) and the stock body panels; not the wheels, engine, inside or add-ons
    std::set<std::string> body, other;
    for (const auto& p : def.parts) {
        if (p.mesh.empty()) continue;
        if (!p.custom && p.region == Region::body && !body_skip(p.name)) body.insert(p.mesh);
        else other.insert(p.mesh);
    }
    std::vector<std::array<Vec3, 3>> tris;
    for (const auto& dp : m.parts) {
        if (dp.open_state || dp.photo_model || dp.node == "model" || dp.node == "Ground" || dp.node.rfind("~", 0) == 0) continue;
        if (!body.count(dp.node) && other.count(dp.node)) continue;
        if (!body.count(dp.node) && lower(dp.node).find("wheel") != std::string::npos) continue;
        for (uint32_t i = dp.first; i + 2 < dp.first + dp.count; i += 3) {
            std::array<Vec3, 3> t;
            for (int k = 0; k < 3; ++k) {
                const auto& v = m.vertices[i + k];
                t[k] = b.canon({v.pos[0], v.pos[1], v.pos[2]});
                b.lo = {std::min(b.lo.x, t[k].x), std::min(b.lo.y, t[k].y), std::min(b.lo.z, t[k].z)};
                b.hi = {std::max(b.hi.x, t[k].x), std::max(b.hi.y, t[k].y), std::max(b.hi.z, t[k].z)};
            }
            tris.push_back(t);
        }
    }
    if (tris.empty()) return;
    const float c = 2.0f;
    b.top.init(b.lo.x, b.hi.x, b.lo.z, b.hi.z, c);
    b.bottom.init(b.lo.x, b.hi.x, b.lo.z, b.hi.z, c);
    b.left.init(b.lo.x, b.hi.x, b.lo.y, b.hi.y, c);
    b.right.init(b.lo.x, b.hi.x, b.lo.y, b.hi.y, c);
    b.front.init(b.lo.y, b.hi.y, b.lo.z, b.hi.z, c);
    b.back.init(b.lo.y, b.hi.y, b.lo.z, b.hi.z, c);
    for (const auto& t : tris) {
        const float e = std::max({length(t[1] - t[0]), length(t[2] - t[1]), length(t[0] - t[2])});
        const int n = std::clamp(int(std::ceil(e / (c * 0.5f))), 1, 400);
        for (int i = 0; i <= n; ++i)
            for (int k = 0; k <= n - i; ++k) {
                const float u = float(i) / n, w = float(k) / n;
                const Vec3 q = t[0] + (t[1] - t[0]) * u + (t[2] - t[0]) * w;
                b.top.put(q.x, q.z, q.y, true);
                b.bottom.put(q.x, q.z, q.y, false);
                b.left.put(q.x, q.y, q.z, false);
                b.right.put(q.x, q.y, q.z, true);
                b.front.put(q.y, q.z, q.x, false);
                b.back.put(q.y, q.z, q.x, true);
            }
    }
}

struct Wheels { bool ok = false; float xf = 0, xr = 0, ay = 0, r = 0, tz = 0; };

Wheels find_wheels(const Model& m, const CarDef& def, const VehicleMounts& mounts, const BodyScan& b) {
    std::vector<std::pair<Vec3, float>> w;  // canonical center, radius
    for (const auto& p : def.wheels) w.push_back({b.canon({p.at[0], p.at[1], p.at[2]}), p.radius});
    if (w.empty())
        for (const char* n : {"wheel_fl", "wheel_fr", "wheel_bl", "wheel_br"})
            if (const MountSpot* s = mounts.spot(n)) w.push_back({b.canon(s->pos), std::max(s->size.x, s->size.y) * 0.5f});
    if (w.empty()) {  // by part names: any stock part named like a wheel (not a steering wheel)
        for (const auto& p : def.parts) {
            const std::string n = lower(p.name);
            if (p.custom || p.mesh.empty() || n.find("wheel") == std::string::npos || n.find("steering") != std::string::npos ||
                n.find("spare") != std::string::npos || n.find("sidecar") != std::string::npos) continue;
            PBox bx;
            for (const auto& dp : m.parts) {
                if (dp.node != p.mesh || dp.open_state) continue;
                for (uint32_t i = dp.first; i < dp.first + dp.count; ++i) {
                    const Vec3 q = b.canon({m.vertices[i].pos[0], m.vertices[i].pos[1], m.vertices[i].pos[2]});
                    bx.lo = {std::min(bx.lo.x, q.x), std::min(bx.lo.y, q.y), std::min(bx.lo.z, q.z)};
                    bx.hi = {std::max(bx.hi.x, q.x), std::max(bx.hi.y, q.y), std::max(bx.hi.z, q.z)};
                }
            }
            if (bx.ok() && bx.s().y > 8) w.push_back({bx.c(), bx.s().y * 0.5f});
        }
    }
    Wheels out;
    if (w.size() < 2) return out;
    float xmin = 1e30f, xmax = -1e30f, r = 0, ay = 0, tz = 0;
    for (const auto& [c, rr] : w) {
        xmin = std::min(xmin, c.x);
        xmax = std::max(xmax, c.x);
    }
    int n = 0;
    for (const auto& [c, rr] : w) {
        r += rr; ay += c.y; ++n;
        tz = std::max(tz, std::abs(c.z) + rr * 0.35f);
    }
    out.xf = xmin; out.xr = xmax; out.r = r / n; out.ay = ay / n; out.tz = tz;
    out.ok = out.xr - out.xf > out.r * 1.5f;
    return out;
}

MountSpot body_spot(const BodyScan& b, const std::string& name, Vec3 c, Vec3 size) {
    MountSpot s;
    s.name = name;
    s.pos = b.canon(c);
    s.size = {std::max(size.x, 0.5f), std::max(size.y, 0.5f), std::max(size.z, 0.5f)};
    if (b.flip) s.rot = {0, 180, 0};
    s.from = "body";
    return s;
}

float nanor(float v, float fallback) { return std::isnan(v) ? fallback : v; }

// The body side at x over a height band: the outermost z (left: smallest) of the band's middle third.
float side_at(const BodyScan& b, bool left, float x, float y0, float y1) {
    float best = std::numeric_limits<float>::quiet_NaN();
    for (float y = y0; y <= y1; y += b.left.cell) {
        const float z = (left ? b.left : b.right).near(x, y, 1);
        if (std::isnan(z)) continue;
        if (std::isnan(best) || (left ? z < best : z > best)) best = z;
    }
    return best;
}

}  // namespace

bool add_body_spots(const AssetPack& pack, const Model& model, const CarDef& def, VehicleMounts& m) {
    auto scan = std::make_shared<BodyScan>();
    BodyScan& b = *scan;
    // facing: the front wheels (or a bike's front wheel) at +x means built facing +x
    {
        BodyScan plain;
        bool plus = false;
        if (const MountSpot* fl = m.spot("wheel_fl"); fl && m.spot("wheel_bl")) plus = fl->pos.x > m.spot("wheel_bl")->pos.x;
        else {
            const PBox fw = stock_box(model, def, plain, {"front wheel", "left front wheel", "front left wheel", "left steer wheel"});
            const PBox rw = stock_box(model, def, plain, {"rear wheel", "left rear wheel", "back left wheel", "left rear wheels",
                                                         "left rear drive wheels", "left front drive wheels"});
            if (fw.ok() && rw.ok()) plus = fw.c().x > rw.c().x;
        }
        b.flip = plus;
    }
    m.classes = vehicle_classes(pack, def);
    scan_body(model, def, b);
    if (std::getenv("GH_SPOTS_DEBUG")) {
        std::set<std::string> nodes;
        for (const auto& p : def.parts)
            if (!p.custom && !p.mesh.empty() && p.region == Region::body && !body_skip(p.name)) nodes.insert(p.name);
        for (const auto& n : nodes) std::fprintf(stderr, "scan part: %s\n", n.c_str());
        const float zc0 = (b.lo.z + b.hi.z) * 0.5f;
        for (float x = b.lo.x; x <= b.hi.x; x += 8)
            std::fprintf(stderr, "x %6.1f top %6.1f bottom %6.1f\n", x, b.top.near(x, zc0, 1), b.bottom.near(x, zc0, 1));
        for (float y = b.lo.y; y <= b.hi.y; y += 4)
            std::fprintf(stderr, "y %6.1f front %6.1f back %6.1f\n", y, b.front.near(y, zc0, 1), b.back.near(y, zc0, 1));
    }
    m.body = scan;
    const size_t before = m.spots.size();
    auto add = [&](const MountSpot& s) { if (!m.spot(s.name)) m.spots.push_back(s); };
    const bool bike = kind_profile(def).base == VehicleKind::bike;
    if (bike) {
        const PBox hl = stock_box(model, def, b, {"headlight", "headlights"});
        const PBox hb = stock_box(model, def, b, {"handlebars", "ape hangers", "clip-ons", "motocross bars"});
        if (hl.ok()) add(body_spot(b, "bike_front", hl.c(), {std::max(hl.s().x, 6.0f), std::max(hl.s().y, 6.0f), 30.0f}));
        if (hb.ok()) add(body_spot(b, "bike_bars", {hb.c().x, hb.hi.y, hb.c().z}, {std::max(hb.s().x, 4.0f), 6.0f, std::max(hb.s().z, 20.0f)}));
        return m.spots.size() > before;
    }
    if (b.lo.x > b.hi.x) return m.spots.size() > before;
    const Wheels w = find_wheels(model, def, m, b);
    const float W = b.hi.z - b.lo.z, zc = (b.lo.z + b.hi.z) * 0.5f;
    const float ground = w.ok ? w.ay - w.r : b.lo.y;
    // ---- hood
    const PBox hood = stock_box(model, def, b, {"hood", "hood panel", "bonnet"});
    if (hood.ok() && hood.s().x > 20) {
        const float hl = hood.s().x, hw = hood.s().z, hz = hood.c().z;
        auto on_hood = [&](const char* name, float fx, float sx, float sz) {
            const float x = hood.lo.x + fx * hl;
            const float y = nanor(b.top.near(x, hz, 3), hood.hi.y);
            add(body_spot(b, name, {x, y + 5.0f, hz}, {sx * hl, 10.0f, sz * hw}));
        };
        on_hood("hood_center", 0.45f, 0.36f, 0.30f);
        on_hood("hood_rear", 0.80f, 0.30f, 0.50f);
        on_hood("hood_front", 0.14f, 0.28f, 0.90f);
        // the hood's back corners (ditch lights at the windshield's foot)
        const float x = hood.hi.x - 4.0f;
        const float y = nanor(b.top.near(x, hood.lo.z + 0.1f * hw, 3), hood.hi.y);
        add(body_spot(b, "cowl", {x, y + 4.0f, hz}, {8.0f, 8.0f, hw}));
    }
    // ---- the nose and tail faces
    float nose_x = 1e30f, tail_x = -1e30f;
    const float y_lo = w.ok ? w.ay - w.r * 0.7f : b.lo.y, y_hi = w.ok ? w.ay + w.r * 2.2f : b.hi.y;
    for (float y = y_lo; y <= y_hi; y += 2)
        for (float z = zc - 0.3f * W; z <= zc + 0.3f * W; z += 2) {
            const float f = b.front.at(y, z), r = b.back.at(y, z);
            if (!std::isnan(f)) nose_x = std::min(nose_x, f);
            if (!std::isnan(r)) tail_x = std::max(tail_x, r);
        }
    auto face_at = [&](bool front, float y) {  // the end face at a height: its farthest point over the middle half
        float best = std::numeric_limits<float>::quiet_NaN();
        for (float z = zc - 0.25f * W; z <= zc + 0.25f * W; z += 2) {
            const float f = (front ? b.front : b.back).at(y, z);
            if (!std::isnan(f) && (std::isnan(best) || (front ? f < best : f > best))) best = f;
        }
        return best;
    };
    auto face_band = [&](bool front, float edge, float depth, float& y0, float& y1) {
        y0 = 1e30f; y1 = -1e30f;
        for (float y = b.lo.y; y <= b.hi.y; y += 2) {
            const float f = face_at(front, y);
            if (std::isnan(f) || (front ? f > edge + depth : f < edge - depth)) continue;
            y0 = std::min(y0, y); y1 = std::max(y1, y);
        }
        return y0 <= y1;
    };
    auto width_at = [&](float x, float y0, float y1) {
        const float l = side_at(b, true, x, y0, y1), r = side_at(b, false, x, y0, y1);
        return (std::isnan(l) || std::isnan(r)) ? W : r - l;
    };
    if (nose_x < 1e29f) {
        float y0, y1;
        if (face_band(true, nose_x, 15.0f, y0, y1)) {
            float t0, t1;
            face_band(true, nose_x, 30.0f, t0, t1);
            const float top = std::max(y1, std::min(t1, y0 + (w.ok ? w.r * 2.6f : 60.0f)));
            const float fw = width_at(nose_x + 12.0f, y0, y0 + (top - y0) * 0.5f);
            add(body_spot(b, "front_bar", {nose_x - 6.0f, (y0 + 2.0f + top) * 0.5f, zc}, {12.0f, top - y0 - 2.0f, fw * 0.88f}));
            // the chin goes under the lowest part of the face (a valance set back under a chrome bumper)
            float cy = y0, cx = nose_x;
            for (float y = b.lo.y; y < y0; y += 1) {
                const float f = face_at(true, y);
                if (!std::isnan(f) && f < nose_x + 40.0f) { cy = y; cx = f; break; }
            }
            add(body_spot(b, "chin", {cx + 11.0f, cy - 1.0f, zc}, {18.0f, 4.0f, fw * 0.86f}));
            const float bh = std::max(8.0f, (top - y0) * 0.42f);
            add(body_spot(b, "nose", {nose_x + 5.0f, y0 + bh * 0.5f, zc}, {10.0f, bh, fw * 0.96f}));
        }
    }
    if (tail_x > -1e29f) {
        float y0, y1;
        if (face_band(false, tail_x, 15.0f, y0, y1)) {
            float t0, t1;
            face_band(false, tail_x, 40.0f, t0, t1);
            const float h = std::min(std::max(t1 - y0, 20.0f) * 0.7f, 70.0f);
            const float tw = width_at(tail_x - 12.0f, y0, y0 + h * 0.5f);
            add(body_spot(b, "tail", {tail_x + 7.0f, y0 + h * 0.5f, zc}, {14.0f, h, tw * 0.8f}));
            add(body_spot(b, "tail_low", {tail_x - 8.0f, y0 - 0.5f, zc}, {16.0f, 5.0f, tw * 0.84f}));
        }
    }
    // ---- trunk lid
    const PBox deck = stock_box(model, def, b, {"trunk lid", "trunk", "deck lid", "decklid"});
    if (deck.ok() && deck.s().x > 12 && deck.s().z > 30) {
        const float x = deck.hi.x - 0.12f * deck.s().x;
        const float y = nanor(b.top.near(x, deck.c().z, 3), deck.hi.y);
        add(body_spot(b, "deck_rear", {x, y + 6.0f, deck.c().z}, {std::max(0.24f * deck.s().x, 10.0f), 12.0f, 0.9f * deck.s().z}));
    }
    // ---- glass and roof
    const PBox ws = stock_box(model, def, b, {"windshield", "front windshield", "windscreen"});
    const PBox rw = stock_box(model, def, b, {"rear window", "back windshield", "rear windshield", "back window"});
    if (rw.ok() && rw.s().z > 30) add(body_spot(b, "rear_window", rw.c(), rw.s()));
    if (ws.ok() && ws.s().z > 30) {
        // the roof: from the windshield's top edge back while the top stays level
        const float x0 = ws.hi.x + 3.0f;
        const float y0 = b.top.near(x0, zc, 2);
        if (!std::isnan(y0) && y0 > ws.hi.y - 8.0f) {
            float x1 = x0;
            for (float x = x0; x < b.hi.x; x += 2) {
                const float y = b.top.near(x, zc, 1);
                if (std::isnan(y) || std::abs(y - y0) > 5.0f + 0.04f * (x - x0)) break;
                x1 = x;
            }
            const float len = x1 - x0;
            if (len > 20) {
                const float xm = (x0 + x1) * 0.5f;
                float z0 = zc, z1 = zc;
                const float ym = b.top.near(xm, zc, 2);
                for (float z = zc; z > b.lo.z; z -= 2) { const float y = b.top.at(xm, z); if (std::isnan(y) || y < ym - 6) break; z0 = z; }
                for (float z = zc; z < b.hi.z; z += 2) { const float y = b.top.at(xm, z); if (std::isnan(y) || y < ym - 6) break; z1 = z; }
                const float rwid = std::max(z1 - z0, 20.0f);
                float top = -1e30f;
                for (float x = x0; x <= x1; x += 2) top = std::max(top, nanor(b.top.at(x, zc), -1e30f));
                add(body_spot(b, "roof_top", {xm, top + 4.0f, zc}, {0.8f * len, 8.0f, 0.82f * rwid}));
                add(body_spot(b, "roof_front", {x0 + 8.0f, nanor(b.top.near(x0 + 8.0f, zc, 2), top) + 4.0f, zc}, {16.0f, 8.0f, 0.9f * rwid}));
                add(body_spot(b, "roof_rear", {x1 - 6.0f, nanor(b.top.near(x1 - 6.0f, zc, 2), top) + 4.0f, zc}, {14.0f, 8.0f, 0.92f * rwid}));
                add(body_spot(b, "roof_center", {xm, nanor(b.top.near(xm, zc, 2), top) + 4.0f, zc}, {10.0f, 8.0f, 10.0f}));
            }
        }
        // a sun visor over the windshield's top edge, ditch-light / mirror / snorkel places at its foot
        add(body_spot(b, "visor", {ws.hi.x - 2.0f, ws.hi.y + 1.0f, zc}, {14.0f, 4.0f, ws.s().z}));
        const float xa = ws.lo.x + 0.15f * ws.s().x, ya = ws.lo.y + 0.25f * ws.s().y;
        const float l = side_at(b, true, xa + 6.0f, ya - 4, ya + 4), r = side_at(b, false, xa + 6.0f, ya - 4, ya + 4);
        if (!std::isnan(l) && !std::isnan(r))
            add(body_spot(b, "mirrors", {xa + 6.0f, ya, (l + r) * 0.5f}, {14.0f, 16.0f, r - l}));
        if (hood.ok()) {
            const float sx0 = ws.lo.x - 22.0f, sx1 = ws.hi.x;
            const float sy0 = hood.hi.y - 14.0f, sy1 = ws.hi.y + 4.0f;
            const float rz = side_at(b, false, ws.lo.x - 10.0f, sy0, sy0 + 10.0f);
            if (!std::isnan(rz))
                add(body_spot(b, "snorkel", {(sx0 + sx1) * 0.5f, (sy0 + sy1) * 0.5f, rz + 4.0f}, {sx1 - sx0, sy1 - sy0, 10.0f}));
        }
        add(body_spot(b, "dash_cam", {ws.hi.x - 5.0f, ws.hi.y - 6.0f, zc + 6.0f}, {5.0f, 5.0f, 5.0f}));
        add(body_spot(b, "gauge_pod", {ws.lo.x + 0.3f * ws.s().x, ws.lo.y + 0.28f * ws.s().y, ws.lo.z + 9.0f}, {8.0f, 10.0f, 7.0f}));
    }
    // ---- sides and wheels
    if (w.ok) {
        const float xm = (w.xf + w.xr) * 0.5f, wb = w.xr - w.xf;
        // the rocker: the body's lowest edge between the wheels
        std::vector<float> lows;
        for (float x = w.xf + w.r * 1.2f; x <= w.xr - w.r * 1.2f; x += 4)
            for (float z : {b.lo.z + 8.0f, b.hi.z - 8.0f})
                if (float y = b.bottom.near(x, z, 2); !std::isnan(y)) lows.push_back(y);
        if (!lows.empty()) {
            std::sort(lows.begin(), lows.end());
            const float rocker = lows[lows.size() / 2];
            const float rw2 = width_at(xm, rocker, rocker + 8.0f);
            add(body_spot(b, "rockers", {xm, rocker + w.r, zc}, {wb, 2 * w.r, rw2}));
        }
        add(body_spot(b, "wheels", {xm, w.ay, zc}, {wb, 2 * w.r, 2 * w.tz}));
        const float aw = std::max(width_at(w.xf, w.ay + w.r * 0.7f, w.ay + w.r * 1.2f), 2 * w.tz);
        add(body_spot(b, "arches", {xm, w.ay, zc}, {wb, 2 * w.r, aw}));
        add(body_spot(b, "under_front", {w.xf, ground + 6.0f, zc}, {w.r * 3.0f, 4.0f, std::min(2 * w.tz * 0.6f, W * 0.6f)}));
    }
    // ---- semi trailers (kind semi_trailer): the trailer class accessories' spots, from the stock parts every trailer
    // has (rigs_trailers.py _chassis): rear bumper, mud flaps, kingpin, landing gear, marker lights, rear doors, deck
    if (kind_profile(def).id == "semi_trailer" && w.ok) {
        const PBox bump = stock_box(model, def, b, {"rear bumper"});
        const PBox flaps = stock_box(model, def, b, {"mud flaps"});
        const PBox kp = stock_box(model, def, b, {"kingpin"});
        const PBox lg = stock_box(model, def, b, {"landing gear"});
        const PBox marks = stock_box(model, def, b, {"marker lights"});
        if (bump.ok()) add(body_spot(b, "tr_bumper", bump.c(), bump.s()));
        if (flaps.ok()) add(body_spot(b, "tr_flaps", flaps.c(), flaps.s()));
        if (kp.ok()) add(body_spot(b, "tr_kingpin", {kp.c().x, kp.lo.y + 4.0f, kp.c().z}, {16.0f, 8.0f, 16.0f}));
        // the marker kit runs along the lowest row of the stock markers (the side rail), not the box's middle
        if (marks.ok()) add(body_spot(b, "tr_markers", {marks.c().x, marks.lo.y + 4.5f, marks.c().z}, {marks.s().x, 9.0f, marks.s().z}));
        // between the landing gear and the front tires: the underside of the body / deck at the sides
        if (lg.ok()) {
            const float x0 = lg.hi.x + 6.0f, x1 = w.xf - w.r - 10.0f;
            if (x1 > x0 + 60.0f) {
                std::vector<float> lows;
                for (float x = x0; x <= x1; x += 8)
                    for (float z : {b.lo.z + 6.0f, b.hi.z - 6.0f})
                        if (float y = b.bottom.near(x, z, 3); !std::isnan(y)) lows.push_back(y);
                const float deck = lows.empty() ? lg.hi.y : (std::sort(lows.begin(), lows.end()), lows[lows.size() / 2]);
                const float sy0 = ground + 12.0f;
                if (deck > sy0 + 10.0f) {
                    add(body_spot(b, "tr_skirts", {(x0 + x1) * 0.5f, (sy0 + deck) * 0.5f, zc}, {x1 - x0, deck - sy0, W - 4.0f}));
                    // under the frame behind the landing gear: a spare tire in the middle, a tool box on the curb side
                    add(body_spot(b, "tr_under", {x0 + 40.0f, deck - 14.0f, zc}, {60.0f, 26.0f, 60.0f}));
                    add(body_spot(b, "tr_box", {x0 + 50.0f, deck - 13.0f, b.hi.z - 22.0f}, {70.0f, 24.0f, 30.0f}));
                }
            }
        }
        const PBox doors = stock_box(model, def, b, {"left rear door"});
        const PBox doors_r = stock_box(model, def, b, {"right rear door"});
        if (doors.ok() && doors_r.ok()) {
            PBox d = doors;
            d.lo = {std::min(d.lo.x, doors_r.lo.x), std::min(d.lo.y, doors_r.lo.y), std::min(d.lo.z, doors_r.lo.z)};
            d.hi = {std::max(d.hi.x, doors_r.hi.x), std::max(d.hi.y, doors_r.hi.y), std::max(d.hi.z, doors_r.hi.z)};
            add(body_spot(b, "tr_tail", {d.hi.x + 20.0f, d.c().y, d.c().z}, {40.0f, d.s().y, d.s().z}));
        }
        PBox deck = stock_box(model, def, b, {"deck", "lower deck", "well deck"});
        if (deck.ok() && deck.s().x > 200.0f)
            add(body_spot(b, "tr_deck", {deck.c().x, deck.hi.y + 8.0f, deck.c().z}, {deck.s().x, 16.0f, deck.s().z}));
    }
    // ---- semis: the deck plate between the sleeper and the fifth wheel (a back-of-cab tool box stands on its front end)
    if (const PBox dp = stock_box(model, def, b, {"deck plate"}); dp.ok() && dp.s().x > 30.0f && dp.s().z > 40.0f)
        add(body_spot(b, "cab_back", {dp.lo.x + 14.0f, dp.hi.y + 12.0f, dp.c().z}, {24.0f, 24.0f, dp.s().z}));
    // ---- pickup bed
    PBox gate = stock_box(model, def, b, {"tailgate", "flatbed tail hatch"});
    float rear = gate.lo.x - 1.0f;
    if (!gate.ok()) {  // a one-piece flatbed (the '77 pickup): its back end
        gate = stock_box(model, def, b, {"flatbed"});
        rear = gate.hi.x - 9.0f;
    }
    if (gate.ok() && w.ok && gate.c().x > (w.xf + w.xr) * 0.5f) {
        const float floor_y = b.top.near(rear - 30.0f, zc, 2);
        if (!std::isnan(floor_y)) {
            float front = rear;
            for (float x = rear - 4.0f; x > w.xf; x -= 2) {
                const float y = b.top.near(x, zc, 1);
                if (std::isnan(y) || y > floor_y + 10.0f) break;
                front = x;
            }
            float z0 = zc, z1 = zc;
            const float xm = (front + rear) * 0.5f;
            for (float z = zc; z > b.lo.z; z -= 2) { const float y = b.top.at(xm, z); if (std::isnan(y) || y > floor_y + 6) break; z0 = z; }
            for (float z = zc; z < b.hi.z; z += 2) { const float y = b.top.at(xm, z); if (std::isnan(y) || y > floor_y + 6) break; z1 = z; }
            float rail = -1e30f;
            for (float z : {z0 - 4.0f, z1 + 4.0f}) rail = std::max(rail, nanor(b.top.near(xm, z, 3), -1e30f));
            if (front < rear - 30 && z1 - z0 > 30 && rail > floor_y + 6) {
                add(body_spot(b, "bed_box", {xm, (floor_y + rail) * 0.5f, (z0 + z1) * 0.5f}, {rear - front, rail - floor_y, z1 - z0 + 2.0f}));
                add(body_spot(b, "bed_front", {front + 6.0f, (floor_y + rail) * 0.5f, (z0 + z1) * 0.5f}, {12.0f, rail - floor_y, z1 - z0 + 2.0f}));
            }
        }
    }
    // ---- inside
    PBox seats = stock_box(model, def, b, {"front seats", "front seat", "seats", "seat"});
    auto from_spot = [&](const char* name) {  // a spot the vehicle already has (a kit part's box), canonical
        PBox o;
        if (const MountSpot* s = m.spot(name); s && s->from.rfind("kit", 0) == 0) {
            const Vec3 c = b.canon(s->pos);
            o.lo = c - s->size * 0.5f;
            o.hi = c + s->size * 0.5f;
        }
        return o;
    };
    if (!seats.ok()) seats = from_spot("seats_front");
    if (seats.ok() && seats.s().z > 30) {
        const float flen = std::min(seats.s().x, 46.0f);
        add(body_spot(b, "front_seats", {seats.lo.x + flen * 0.5f, seats.c().y, seats.c().z}, {flen, seats.s().y, seats.s().z}));
        const float ytop = seats.hi.y, ymid = seats.lo.y + seats.s().y * 0.55f;
        add(body_spot(b, "seat_backs", {seats.lo.x + flen + 3.0f, (ytop + ymid) * 0.5f + 4.0f, seats.c().z}, {6.0f, ytop - ymid + 8.0f, seats.s().z}));
        add(body_spot(b, "console", {seats.lo.x - 2.0f, seats.lo.y + 8.0f, zc}, {14.0f, 16.0f, 8.0f}));
        if (ws.ok()) {
            const float x0 = ws.lo.x + 0.5f * ws.s().x, x1 = seats.lo.x + flen + 6.0f;
            const float roof = nanor(b.top.near((x0 + x1) * 0.5f, zc, 2), ws.hi.y) - 3.5f;
            if (x1 > x0 + 20 && roof > seats.lo.y + 20)
                add(body_spot(b, "cabin", {(x0 + x1) * 0.5f, (seats.lo.y + roof) * 0.5f, seats.c().z},
                              {x1 - x0, roof - seats.lo.y, seats.s().z + 4.0f}));
        }
    }
    const PBox sw = stock_box(model, def, b, {"steering wheel"});
    if (sw.ok()) {
        add(body_spot(b, "steering", sw.c(), {std::max(sw.s().x, 1.0f), sw.s().y, sw.s().z}));
        add(body_spot(b, "under_dash", {sw.lo.x - 2.0f, sw.lo.y - 3.0f, zc}, {10.0f, 4.0f, 14.0f}));
    }
    return m.spots.size() > before;
}

namespace {

std::vector<std::string> classes_of(const CarDef& def, const nlohmann::json* table) {
    std::set<std::string> out;
    auto put = [&](std::string s) { s = lower(s); if (!s.empty()) out.insert(s); };
    put(def.cls);
    for (const auto& t : def.tags) put(t);
    const KindProfile& k = kind_profile(def);
    put(k.id);
    if (k.base == VehicleKind::bike) put("bike");
    int year = def.year;
    if (table && table->is_object()) {
        const auto& j = *table;
        if (j.contains("vehicles") && j["vehicles"].is_object() && j["vehicles"].contains(def.folder)) {
            const auto& e = j["vehicles"][def.folder];
            if (e.is_object()) {
                for (const auto& c : str_list(e, "classes")) put(c);
                for (const auto& c : str_list(e, "not")) put("not:" + c);  // parts it should not take ("*" = all)
                if (year <= 0 && e.contains("year") && e["year"].is_number_integer()) year = e["year"].get<int>();
            }
        }
        if (j.contains("kinds") && j["kinds"].is_object() && j["kinds"].contains(k.id))
            for (const auto& c : str_list(j["kinds"], k.id.c_str())) put(c);
    }
    if (year <= 0)  // "1967 Ford Mustang", "2005 Honda Ruckus"
        for (size_t i = 0; i + 4 <= def.name.size(); ++i) {
            auto dig = [&](size_t at) { return at < def.name.size() && std::isdigit(static_cast<unsigned char>(def.name[at])); };
            if (!dig(i) || !dig(i + 1) || !dig(i + 2) || !dig(i + 3) || (i > 0 && dig(i - 1)) || dig(i + 4)) continue;
            const int y = std::atoi(def.name.substr(i, 4).c_str());
            if (y >= 1890 && y <= 2030) { year = y; break; }
        }
    if (year > 0) put(year < 1945 ? "antique" : year <= 1975 ? "classic" : year <= 1990 ? "older" : "modern");
    return {out.begin(), out.end()};
}

}  // namespace

std::vector<std::string> vehicle_classes(const AssetPack& pack, const CarDef& def) {
    const auto table = pack.load_json("parts/library/classes.json");
    return classes_of(def, table ? &*table : nullptr);
}

bool part_fits_classes(const LibPart& p, const std::vector<std::string>& vehicle, std::string* why) {
    if (p.classes.empty()) return true;
    for (const std::string& n : {std::string("not:*"), "not:" + lower(p.id)})
        if (std::binary_search(vehicle.begin(), vehicle.end(), n)) {
            if (why) *why = "this vehicle has its own or has no room for it";
            return false;
        }
    for (const auto& c : p.classes)
        if (std::binary_search(vehicle.begin(), vehicle.end(), c)) return true;
    if (why) *why = "not made for this class of vehicle";
    return false;
}

bool load_mounts(const AssetPack& pack, const AssetPack* custom, const std::string& car, VehicleMounts& out, bool body) {
    const std::string rel = kit_folder(car) + "mounts.json";
    bool got = false;
    for (const AssetPack* p : {custom, &pack}) {
        if (!p || !p->exists(rel)) continue;
        if (auto j = p->load_json(rel); j && mounts_from_json(*j, out)) {
            if (out.car.empty()) out.car = car;
            got = true;
            break;
        }
    }
    if (got && !body) return true;
    // no spots written down: guess them from the model (the player's own cars live in custom); body: measure it too
    for (const AssetPack* p : {&pack, custom}) {
        if (!p || !p->exists("cars/" + car + "/car.json")) continue;
        CarDef def;
        Model model;
        std::string err;
        if (!load_cardef(*p, car, def, err, false) || !load_original_model(*p, "cars/" + car + "/" + car + ".gltf", model, err)) continue;
        if (!got) {
            nlohmann::json recipe;
            if (auto r = pack.load_json("parts/library/spots.json")) recipe = *r;
            out = guess_mounts(model, def, recipe);
            out.car = car;
            out.kind = vehicle_kind_name(def.kind);  // car.json "kind", read by load_cardef
        }
        if (body) {
            // the Enhanced look of an official car when the pack ships one (its panels sit a little differently)
            const std::string rrel = "remodel/cars/" + car + "/" + car + ".gltf";
            Model look;
            if (p->exists(rrel) && load_original_model(*p, rrel, look, err)) add_body_spots(pack, look, def, out);
            else add_body_spots(pack, model, def, out);
        }
        return !out.spots.empty();
    }
    return got;
}

namespace {

Vec3 rotate_deg(Vec3 v, Vec3 deg) {  // about x, then y, then z
    const float k = 3.14159265f / 180.0f;
    float c = std::cos(deg.x * k), s = std::sin(deg.x * k);
    v = {v.x, c * v.y - s * v.z, s * v.y + c * v.z};
    c = std::cos(deg.y * k); s = std::sin(deg.y * k);
    v = {c * v.x + s * v.z, v.y, -s * v.x + c * v.z};
    c = std::cos(deg.z * k); s = std::sin(deg.z * k);
    return {c * v.x - s * v.y, s * v.x + c * v.y, v.z};
}

}  // namespace

Vec3 fit_point(const MountSpot& s, Vec3 k, Vec3 p) {
    if (s.mirror) p.z = -p.z;
    return s.pos + rotate_deg({p.x * k.x, p.y * k.y, p.z * k.z}, s.rot);
}

Vec3 fit_normal(const MountSpot& s, Vec3 k, Vec3 n) {
    if (s.mirror) n.z = -n.z;
    return normalize(rotate_deg({n.x / k.x, n.y / k.y, n.z / k.z}, s.rot));
}

Vec3 fit_scale(const LibPart& p, const MountSpot& s) {
    auto r = [](float a, float b) { return std::clamp(a / std::max(b, 0.1f), 0.2f, 5.0f); };
    Vec3 k{r(s.size.x, p.size.x), r(s.size.y, p.size.y), r(s.size.z, p.size.z)};
    if (p.uniform) {
        const float g = std::cbrt(k.x * k.y * k.z);
        k = {g, g, g};
    }
    return k;
}

// ---- roles and ids

std::vector<std::string> role_words(const std::string& name) {
    static const std::map<std::string, std::string> same = {
        {"rear", "back"}, {"muffler", "exhaust"}, {"mufflers", "exhaust"}, {"exhausts", "exhaust"}, {"bonnet", "hood"},
        {"windscreen", "windshield"}, {"flatbed", "trunk"}, {"boot", "trunk"}, {"tyre", "tire"}, {"tyres", "tire"}};
    static const std::set<std::string> filler = {"the", "a", "of", "stock", "v8", "v6", "v12", "cyl", "inline"};
    std::vector<std::string> w;
    std::string cur;
    auto flush = [&]() {
        if (cur.empty()) return;
        std::string x = cur;
        cur.clear();
        if (std::all_of(x.begin(), x.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); })) return;
        if (filler.count(x)) return;
        if (auto it = same.find(x); it != same.end()) x = it->second;
        else if (x.size() > 3 && x.back() == 's' && x[x.size() - 2] != 's') x.pop_back();  // seats -> seat
        if (std::find(w.begin(), w.end(), x) == w.end()) w.push_back(x);
    };
    for (char c : lower(name)) {
        if (std::isalnum(static_cast<unsigned char>(c))) cur += c;
        else flush();
    }
    flush();
    if (std::find(w.begin(), w.end(), "block") != w.end()) return {"block"};  // "Engine Block" = "351 V8 block"
    std::sort(w.begin(), w.end());
    return w;
}

int find_role(const CarDef& def, const std::string& role, int skip_id) {
    size_t start = 0;
    while (start <= role.size()) {
        size_t bar = role.find('|', start);
        const std::string alt = role.substr(start, bar == std::string::npos ? std::string::npos : bar - start);
        const auto want = role_words(alt);
        int best = -1, best_extra = 1 << 20;
        bool best_custom = true;
        if (!want.empty())
            for (const auto& p : def.parts) {
                if (p.id == skip_id) continue;
                const auto have = role_words(p.name);
                if (!std::includes(have.begin(), have.end(), want.begin(), want.end())) continue;
                const int extra = int(have.size() - want.size());
                if (best < 0 || extra < best_extra || (extra == best_extra && best_custom && !p.custom)) {
                    best = p.id;
                    best_extra = extra;
                    best_custom = p.custom;
                }
            }
        if (best >= 0) return best;
        if (bar == std::string::npos) break;
        start = bar + 1;
    }
    return -1;
}

int alloc_kit_id(const CarDef& def, int region, bool universal, int hint) {
    constexpr int acc_lo = 1200, acc_hi = 1300;  // class accessories (any tab): their own id when free, else the next
    if (hint >= acc_lo && hint < acc_hi) {
        for (int id = hint; id < acc_hi; ++id) if (!def.part(id)) return id;
        for (int id = acc_lo; id < hint; ++id) if (!def.part(id)) return id;
        return -1;
    }
    const int lo = region == 1 ? 60 : region == 3 ? 1060 : 160;
    auto in_universal = [](int id) { return (id >= 180 && id < 190) || (id >= 1080 && id < 1090); };
    constexpr int wheels_lo = 1100, wheels_hi = 1140;  // running gear: tires and rims (40 a car: 5 + 5 a wheel)
    auto in_range = [&](int id) { return (id >= lo && id < lo + 40) || (region == 3 && id >= wheels_lo && id < wheels_hi); };
    auto ok = [&](int id) { return in_range(id) && !def.part(id) && (universal || !in_universal(id)); };
    if (hint >= 0 && ok(hint)) return hint;
    if (universal && region != 1)
        for (int id = lo + 20; id < lo + 30; ++id) if (ok(id)) return id;
    for (int id = lo; id < lo + 40; ++id)
        if (ok(id) && !in_universal(id)) return id;
    if (region == 3)
        for (int id = wheels_lo; id < wheels_hi; ++id) if (ok(id)) return id;
    if (universal)
        for (int id = lo; id < lo + 40; ++id) if (ok(id)) return id;
    return -1;
}

uint64_t free_mutex_bit(const CarDef& def) {
    uint64_t used = 0;
    for (const auto& p : def.parts) used |= p.mutex;
    for (int b = 0; b < 64; ++b)
        if (!(used & (uint64_t(1) << b))) return uint64_t(1) << b;
    return 0;
}

bool fits_kind(Fits f, const std::string& kind) {
    if (f == Fits::both) return true;
    return (f == Fits::bike) == (kind_profile(kind).base == VehicleKind::bike);
}

bool wheel_part(const LibPart& p) {
    if (p.spot == "wheels") return false;  // a class accessory along the wheels (rock lights)
    if (p.spot.rfind("wheel", 0) == 0 || p.spot.rfind("tire", 0) == 0 || p.spot.rfind("tyre", 0) == 0 || p.spot.rfind("rim", 0) == 0) return true;
    const auto words = role_words(p.name);
    for (const char* w : {"steering", "carrier", "hitch"})  // a steering wheel, a spare tire carrier, a fifth-wheel hitch
        if (std::find(words.begin(), words.end(), w) != words.end()) return false;
    for (const auto& w : words)
        if (w == "tyre" || w == "tire" || w == "rim" || w == "wheel" || w == "hubcap") return true;
    return false;
}

bool part_fits_kind(const LibPart& p, const std::string& kind_in, std::string* why) {
    const KindProfile& k = kind_profile(kind_in);
    auto no = [&](std::string w) { if (why) *why = std::move(w); return false; };
    if (!p.kinds.empty()) {  // the part says exactly which types it fits
        if (kinds_match(p.kinds, k.id)) return true;
        return no("not made for a " + k.noun);
    }
    if (!fits_kind(p.fits, k.id))
        return no(p.fits == Fits::bike ? "a bike part, this is a " + k.noun : "a car part, this is a " + k.noun);
    // tires and wheels never cross families (a car tire on an ATV, a bike tire on a car)
    if (wheel_part(p) && p.fits != Fits::both && k.tires != (p.fits == Fits::bike ? "bike" : "car"))
        return no("a " + std::string(p.fits == Fits::bike ? "bike" : "car") + " wheel, this " + k.noun + " takes its own");
    return true;
}

// ---- fitting

FitResult fit_part(const LibPart& lp, const Model& mesh, const CarDef& def_in, const VehicleMounts& mounts,
                   const std::vector<LibPart>* lib) {
    FitResult r;
    // the car's own kind (car.json "kind", CarDef.kind) wins; mounts.json's "kind" only says it for a def without one
    std::string kind = kind_profile(def_in).id;
    if (kind == "car" && !mounts.kind.empty()) kind = mounts.kind;
    if (!part_fits_kind(lp, kind, &r.why)) return r;
    // then its classes (class accessories): the vehicle's from its measured mounts, else from car.json alone
    if (!lp.classes.empty() && !part_fits_classes(lp, mounts.classes.empty() ? classes_of(def_in, nullptr) : mounts.classes, &r.why))
        return r;
    const MountSpot* spot = mounts.spot(lp.spot);
    if (!spot) { r.why = "no " + lp.spot + " spot"; return r; }
    CarDef def = def_in;  // grows as mutex bits are handed out
    // the same part already there? A kit or overlay part takes this one's place (its id and node); an official one stays.
    const auto me = role_words(lp.name);
    const PartDef* same = nullptr;
    for (const auto& p : def.parts)
        if (role_words(p.name) == me) { same = &p; break; }
    if (same && !same->kit) { r.why = "already has " + same->name; return r; }
    PartDef p;
    p.name = lp.name;
    p.custom = lp.aftermarket;
    p.region = Region(std::clamp(lp.region, 1, 3));
    p.cost_min = lp.cost_min;
    p.cost_max = std::max(lp.cost_min, lp.cost_max);
    p.special = lp.special;
    p.kit = true;
    p.sizes = lp.sizes;
    p.stripe = lp.stripe;
    p.stance_step = lp.stance_step;
    if (same) {
        p.id = same->id;
        p.mesh = same->mesh;
        r.replaces = true;
    } else {
        p.id = alloc_kit_id(def, lp.region, lp.universal, lp.id_hint);
        if (p.id < 0) { r.why = "no free part number"; return r; }
        // a node name of its own
        const std::string base = lib_mesh_name(lp);
        std::set<std::string> nodes;
        for (const auto& q : def.parts) nodes.insert(q.mesh);
        p.mesh = base;
        for (int n = 2; nodes.count(p.mesh); ++n) p.mesh = base + std::to_string(n);
    }
    // keep a replaced part's mutex bits (other parts may swap with it)
    if (same) p.mutex = same->mutex;
    // rules: roles -> this vehicle's ids
    for (const auto& role : lp.needs) {
        const int id = find_role(def, role, p.id);
        if (id < 0) { r.why = "needs " + role.substr(0, role.find('|')) + ", which " + (def.name.empty() ? def.folder : def.name) + " has none of"; return r; }
        if (std::find(p.attach_dep.begin(), p.attach_dep.end(), id) == p.attach_dep.end()) p.attach_dep.push_back(id);
    }
    for (const auto& role : lp.off_first)
        if (int id = find_role(def, role, p.id); id >= 0 &&
            std::find(p.remove_dep.begin(), p.remove_dep.end(), id) == p.remove_dep.end()) p.remove_dep.push_back(id);
    auto share_bit = [&](int id, bool stands) {
        PartDef* t = nullptr;
        for (auto& q : def.parts) if (q.id == id) t = &q;
        if (!t) return true;
        if (stands && std::find(p.stands_for.begin(), p.stands_for.end(), id) == p.stands_for.end()) p.stands_for.push_back(id);
        if (t->mutex & p.mutex) return true;  // already can't go together
        uint64_t bit = 0;
        if (t->mutex) { bit = t->mutex & (~t->mutex + 1); }  // its lowest bit: whatever swaps with it already
        else {
            CarDef with = def;
            with.parts.push_back(p);
            bit = free_mutex_bit(with);
            if (!bit) return false;
            t->mutex |= bit;
            KitPatch pt;
            pt.id = id;
            pt.mutex = bit;
            add_patch(r.patches, pt);
        }
        p.mutex |= bit;
        return true;
    };
    for (const auto& role : lp.swaps)
        if (int id = find_role(def, role, p.id); id >= 0 && !share_bit(id, true)) { r.why = "no free swap group"; return r; }
    for (const auto& role : lp.blocked_by)
        if (int id = find_role(def, role, p.id); id >= 0 && !share_bit(id, false)) { r.why = "no free swap group"; return r; }
    for (const auto& role : lp.covers)
        if (int id = find_role(def, role, p.id); id >= 0) {
            KitPatch pt;
            pt.id = id;
            pt.remove_dep.push_back(p.id);
            add_patch(r.patches, pt);
        }
    // slots: one bit per slot shared by the vehicle's parts of that slot (and of slots that clash with it)
    if (lib && (!lp.slot.empty() || !lp.clashes.empty())) {
        auto lib_of = [&](const PartDef& q) -> const LibPart* {
            const auto w = role_words(q.name);
            for (const auto& l : *lib) if (!l.slot.empty() && role_words(l.name) == w) return &l;
            return nullptr;
        };
        auto in_slot = [&](const PartDef& q, const std::string& slot) {
            if (q.id == p.id) return false;
            if (const LibPart* l = lib_of(q))
                return l->slot == slot || std::find(l->clashes.begin(), l->clashes.end(), slot) != l->clashes.end();
            const auto w = role_words(q.name);
            for (const auto& l : *lib)
                if (l.slot == slot)
                    for (const auto& role : l.slot_with) if (role_words(role) == w) return true;
            return false;
        };
        std::vector<std::string> slots;
        if (!lp.slot.empty()) slots.push_back(lp.slot);
        for (const auto& c : lp.clashes) if (std::find(slots.begin(), slots.end(), c) == slots.end()) slots.push_back(c);
        auto new_bit = [&]() {
            CarDef with = def;
            with.parts.push_back(p);
            return free_mutex_bit(with);
        };
        auto give = [&](PartDef* q, uint64_t bit) {
            q->mutex |= bit;
            KitPatch pt;
            pt.id = q->id;
            pt.mutex = bit;
            add_patch(r.patches, pt);
        };
        for (const auto& slot : slots) {
            // library parts of the slot share one bit; the vehicle's own parts of it (slot_with) each get their own
            // bit with the new part, so a left and a right fender skirt still go on together
            std::vector<PartDef*> acc, own;
            for (auto& q : def.parts) if (in_slot(q, slot)) (lib_of(q) ? acc : own).push_back(&q);
            uint64_t others = 0;  // bits of the parts outside the slot
            for (const auto& q : def.parts) if (!in_slot(q, slot) && q.id != p.id) others |= q.mutex;
            if (!acc.empty()) {
                uint64_t common = ~uint64_t(0), own_bits = 0;
                for (auto* q : acc) common &= q->mutex;
                for (auto* q : own) own_bits |= q->mutex;
                uint64_t bit = common & ~others & ~own_bits;
                bit &= ~bit + 1;
                if (!bit) {
                    bit = new_bit();
                    if (!bit) { r.why = "no free swap group"; return r; }
                    for (auto* q : acc) give(q, bit);
                }
                p.mutex |= bit;
            }
            for (auto* q : own) {
                if (q->mutex & p.mutex & ~others) continue;  // already can't go together
                uint64_t mates = 0;  // bits of the slot's other own parts
                for (auto* o : own) if (o != q) mates |= o->mutex;
                uint64_t bit = q->mutex & ~others & ~mates;
                bit &= ~bit + 1;
                if (!bit) {
                    bit = new_bit();
                    if (!bit) { r.why = "no free swap group"; return r; }
                    give(q, bit);
                }
                p.mutex |= bit;
                for (auto* a : acc) if (!(a->mutex & bit)) give(a, bit);  // the slot's other accessories clash with it too
            }
        }
    }
    // shape: snapped to the spot, scaled to its size ("axles": each half on its own axle, scaled by the wheel size),
    // then bent onto the body's surface where the part conforms to it
    Vec3 k = fit_scale(lp, *spot);
    float ka = 1;  // anchored parts: the one scale of their pieces
    if (lp.anchor == "axles") ka = std::clamp(spot->size.y / std::max(lp.size.y, 0.1f), 0.2f, 5.0f);
    else if (lp.anchor == "pairs")
        ka = std::clamp(std::sqrt(spot->size.x / std::max(lp.size.x, 0.1f) * spot->size.y / std::max(lp.size.y, 0.1f)), 0.2f, 5.0f);
    else if (lp.anchor == "wheel" || lp.anchor == "spare") {  // the size of the vehicle's own wheels (made for a 49-unit one)
        float d = 0;
        for (const auto& s : mounts.spots)
            if (s.name.rfind("wheel_b", 0) == 0 || (d <= 0 && s.name.rfind("wheel_", 0) == 0)) d = std::max(s.size.y, s.size.z);
        ka = d > 0 ? std::clamp(d / 49.0f, 0.3f, 3.0f) : k.y;
    }
    if (lp.anchor == "wheel") k = {ka, 1.0f, ka};  // y: pinned to the spot bottom in anchored()
    else if (lp.anchor == "spare") k = {ka, ka, ka};  // centered on the spot
    else if (!lp.anchor.empty()) k = {lp.anchor == "axles" ? 1.0f : ka, ka, 1.0f};
    auto anchored = [&](Vec3 q) {
        if (lp.anchor.empty() || lp.anchor == "spare") return q;
        if (lp.anchor == "wheel") {  // wheel size, standing on the bottom of the spot
            q.y = -spot->size.y * 0.5f + (q.y + lp.size.y * 0.5f) * ka;
            return q;
        }
        auto pin = [&](float v, float half_spot, float half_part) {
            const float sg = v < 0 ? -1.0f : 1.0f;
            return sg * half_spot + (v - sg * half_part) * ka;
        };
        if (lp.anchor == "axles") q.x = pin(q.x, spot->size.x * 0.5f, lp.size.x * 0.5f);
        q.z = pin(q.z, spot->size.z * 0.5f, lp.size.z * 0.5f);
        return q;
    };
    const Vec3 kn = lp.anchor.empty() ? k : Vec3{ka, ka, ka};
    const BodyScan* body = mounts.body.get();
    auto place = [&](Vec3 q) {
        Vec3 w = fit_point(*spot, k, anchored(q));
        if (!body || lp.conform.empty()) return w;
        Vec3 c = body->canon(w);
        if (lp.conform == "top") {
            const float base = body->canon(fit_point(*spot, k, anchored({0, -lp.size.y * 0.5f, 0}))).y;
            const float s = body->top.near(c.x, c.z, 2);
            if (!std::isnan(s)) {
                const float up = q.y + lp.size.y * 0.5f;
                const float wgt = lp.conform_band > 0 ? std::clamp(1.0f - up / lp.conform_band, 0.0f, 1.0f) : 1.0f;
                c.y += (s - base) * wgt;
            }
        } else {
            const bool left_side = q.z < 0;
            const Vec3 ref = body->canon(fit_point(*spot, k, anchored({q.x, q.y, left_side ? -lp.size.z * 0.5f : lp.size.z * 0.5f})));
            const float s = (left_side ? body->left : body->right).near(c.x, c.y, 2);
            if (!std::isnan(s)) {
                const float in = lp.size.z * 0.5f - std::abs(q.z);
                const float wgt = lp.conform_band > 0 ? std::clamp(1.0f - in / lp.conform_band, 0.0f, 1.0f) : 1.0f;
                c.z += (s - ref.z) * wgt;
            }
        }
        return body->canon(c);
    };
    for (const auto& b : lp.bolts) {
        const Vec3 w = place({b[0], b[1], b[2]});
        p.bolts.push_back({w.x, w.y, w.z});
    }
    r.meshes = model_to_meshes(mesh);
    for (auto& m : r.meshes.meshes) {
        m.name = p.mesh;
        for (auto& v : m.verts) {
            const Vec3 w = place({v.pos[0], v.pos[1], v.pos[2]});
            const Vec3 n = fit_normal(*spot, kn, {v.normal[0], v.normal[1], v.normal[2]});
            v.pos[0] = w.x; v.pos[1] = w.y; v.pos[2] = w.z;
            v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
        }
        if (spot->mirror)  // mirrored: turn each triangle the other way round so it still faces out
            for (size_t i = 0; i + 2 < m.verts.size(); i += 3) std::swap(m.verts[i + 1], m.verts[i + 2]);
    }
    r.meshes.pivots.clear();
    r.meshes.axes.clear();
    r.meshes.pivots[p.mesh] = spot->pos;
    r.meshes.axes[p.mesh] = fit_normal(*spot, {1, 1, 1}, {0, 0, 1});
    r.part = std::move(p);
    r.ok = true;
    return r;
}

std::vector<FitReport> fit_to_vehicles(const LibPart& lp, const AssetPack& lib_pack, const AssetPack& pack,
                                       const AssetPack& custom, const std::string& custom_root,
                                       const std::vector<std::string>& cars) {
    std::vector<FitReport> out;
    Model mesh;
    std::string err;
    std::vector<LibPart> lib;  // for slot rules
    if (!load_lib_mesh(lib_pack, lp, mesh, err)) {
        for (const auto& c : cars) out.push_back({c, false, -1, err});
        return out;
    }
    for (const auto& car : cars) {
        FitReport rep;
        rep.car = car;
        const AssetPack& car_pack = pack.exists("cars/" + car + "/car.json") ? pack : custom;
        CarDef def;
        VehicleMounts mounts;
        if (!load_merged_cardef(car_pack, &custom, car, def, err)) { rep.why = err; out.push_back(rep); continue; }
        const bool body = !lp.classes.empty() || !lp.conform.empty() || !lp.anchor.empty();  // class accessories measure the body
        if (!load_mounts(car_pack, &custom, car, mounts, body)) { rep.why = "no mount spots"; out.push_back(rep); continue; }
        if (body && lib.empty()) lib = list_library(lib_pack, nullptr);
        FitResult fr = fit_part(lp, mesh, def, mounts, lib.empty() ? nullptr : &lib);
        if (!fr.ok) { rep.why = fr.why; out.push_back(rep); continue; }
        PlayerOverlay o;
        if (!open_overlay(custom_root, car, o, &err)) { rep.why = err; out.push_back(rep); continue; }
        overlay_put(o, fr.part, fr.meshes, fr.patches);
        if (!save_overlay(custom_root, o, err)) { rep.why = err; out.push_back(rep); continue; }
        rep.ok = true;
        rep.id = fr.part.id;
        out.push_back(rep);
    }
    return out;
}

bool inside_spot(const std::string& spot) {
    for (const char* s : {"front_seats", "seat_backs", "cabin", "gauge_pod", "console", "steering", "under_dash", "dash_cam"})
        if (spot == s) return true;
    return false;
}

ClassFit fit_class_accessories(const AssetPack& lib_pack, const std::vector<LibPart>& lib, const CarDef& def_in,
                               const VehicleMounts& mounts) {
    ClassFit out;
    CarDef def = def_in;
    std::vector<const LibPart*> todo;
    for (const auto& l : lib) if (!l.classes.empty()) todo.push_back(&l);
    std::stable_sort(todo.begin(), todo.end(), [](const LibPart* a, const LibPart* b) { return a->id_hint < b->id_hint; });
    std::string kind = kind_profile(def).id;
    if (kind == "car" && !mounts.kind.empty()) kind = mounts.kind;
    for (const LibPart* lp : todo) {
        std::string why;
        if (!part_fits_kind(*lp, kind, &why) || !part_fits_classes(*lp, mounts.classes, &why)) { out.skipped.push_back({lp->id, why}); continue; }
        if (!mounts.spot(lp->spot)) { out.skipped.push_back({lp->id, "no " + lp->spot + " spot"}); continue; }
        const auto me = role_words(lp->name);
        if (std::any_of(def.parts.begin(), def.parts.end(), [&](const PartDef& q) { return role_words(q.name) == me; })) {
            out.skipped.push_back({lp->id, "has one already"});
            continue;
        }
        // needs only what the vehicle has (a scoop needs the hood where there is one)
        LibPart l = *lp;
        l.needs.erase(std::remove_if(l.needs.begin(), l.needs.end(), [&](const std::string& role) { return find_role(def, role) < 0; }),
                      l.needs.end());
        Model mesh;
        std::string err;
        if (!load_lib_mesh(lib_pack, l, mesh, err)) { out.skipped.push_back({lp->id, err}); continue; }
        FitResult fr = fit_part(l, mesh, def, mounts, &lib);
        if (!fr.ok) { out.skipped.push_back({lp->id, fr.why}); continue; }
        for (const auto& pt : fr.patches)
            for (auto& q : def.parts)
                if (q.id == pt.id) {
                    q.mutex |= pt.mutex;
                    for (int d : pt.remove_dep)
                        if (std::find(q.remove_dep.begin(), q.remove_dep.end(), d) == q.remove_dep.end()) q.remove_dep.push_back(d);
                }
        def.parts.push_back(fr.part);
        out.fitted.push_back(std::move(fr));
    }
    return out;
}

}  // namespace gh
