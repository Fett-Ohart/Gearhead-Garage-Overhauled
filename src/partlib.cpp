#include "partlib.h"
#include "kinds.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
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
    nlohmann::json bolts = nlohmann::json::array();
    for (const auto& b : p.bolts) bolts.push_back({b[0], b[1], b[2]});
    j["bolts"] = bolts;
    if (!p.from.empty()) j["from"] = p.from;
    if (!p.model.is_null()) j["model"] = p.model;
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
    p.uniform = j.value("scale", std::string("uniform")) != "fit";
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
        "wheel_f", "wheel_r", "tank", "handlebars", "seat", "fork", "swingarm", "exhaust"};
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

bool load_mounts(const AssetPack& pack, const AssetPack* custom, const std::string& car, VehicleMounts& out) {
    const std::string rel = kit_folder(car) + "mounts.json";
    for (const AssetPack* p : {custom, &pack}) {
        if (!p || !p->exists(rel)) continue;
        if (auto j = p->load_json(rel); j && mounts_from_json(*j, out)) {
            if (out.car.empty()) out.car = car;
            return true;
        }
    }
    // no spots written down: guess them from the model (the player's own cars live in custom)
    for (const AssetPack* p : {&pack, custom}) {
        if (!p || !p->exists("cars/" + car + "/car.json")) continue;
        CarDef def;
        Model model;
        std::string err;
        if (!load_cardef(*p, car, def, err, false) || !load_original_model(*p, "cars/" + car + "/" + car + ".gltf", model, err)) continue;
        nlohmann::json recipe;
        if (auto r = pack.load_json("parts/library/spots.json")) recipe = *r;
        out = guess_mounts(model, def, recipe);
        out.car = car;
        out.kind = vehicle_kind_name(def.kind);  // car.json "kind", read by load_cardef
        return !out.spots.empty();
    }
    return false;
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
        {"rear", "back"}, {"muffler", "exhaust"}, {"mufflers", "exhaust"}, {"exhausts", "exhaust"}, {"bonnet", "hood"}, {"silencer", "exhaust"}, {"silencers", "exhaust"},
        {"windscreen", "windshield"}, {"flatbed", "trunk"}, {"boot", "trunk"}, {"tyre", "tire"}, {"tyres", "tire"}, {"tires", "tire"}};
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

uint32_t free_mutex_bit(const CarDef& def) {
    uint32_t used = 0;
    for (const auto& p : def.parts) used |= p.mutex;
    for (int b = 0; b < 32; ++b)
        if (!(used & (1u << b))) return 1u << b;
    return 0;
}

bool fits_kind(Fits f, const std::string& kind) {
    if (f == Fits::both) return true;
    return (f == Fits::bike) == (kind_profile(kind).base == VehicleKind::bike);
}

bool wheel_part(const LibPart& p) {
    if (p.spot.rfind("wheel", 0) == 0 || p.spot.rfind("tire", 0) == 0 || p.spot.rfind("tyre", 0) == 0 || p.spot.rfind("rim", 0) == 0) return true;
    const auto words = role_words(p.name);
    if (std::find(words.begin(), words.end(), "steering") != words.end()) return false;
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

FitResult fit_part(const LibPart& lp, const Model& mesh, const CarDef& def_in, const VehicleMounts& mounts) {
    FitResult r;
    // the car's own kind (car.json "kind", CarDef.kind) wins; mounts.json's "kind" only says it for a def without one
    std::string kind = kind_profile(def_in).id;
    if (kind == "car" && !mounts.kind.empty()) kind = mounts.kind;
    if (!part_fits_kind(lp, kind, &r.why)) return r;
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
        uint32_t bit = 0;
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
    // shape: snapped to the spot, scaled to its size
    const Vec3 k = fit_scale(lp, *spot);
    for (const auto& b : lp.bolts) {
        const Vec3 w = fit_point(*spot, k, {b[0], b[1], b[2]});
        p.bolts.push_back({w.x, w.y, w.z});
    }
    r.meshes = model_to_meshes(mesh);
    for (auto& m : r.meshes.meshes) {
        m.name = p.mesh;
        for (auto& v : m.verts) {
            const Vec3 w = fit_point(*spot, k, {v.pos[0], v.pos[1], v.pos[2]});
            const Vec3 n = fit_normal(*spot, k, {v.normal[0], v.normal[1], v.normal[2]});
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
        if (!load_mounts(car_pack, &custom, car, mounts)) { rep.why = "no mount spots"; out.push_back(rep); continue; }
        FitResult fr = fit_part(lp, mesh, def, mounts);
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

}  // namespace gh
