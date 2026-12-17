#include <cstring>
#include "cardef.h"

#include <cctype>
#include <set>
#include "autoparts.h"
#include "kinds.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "kit.h"
#include "model.h"
#include "tags.h"

namespace gh {

VehicleKind vehicle_kind_from(const std::string& s) { return kind_profile(s).base; }
const char* vehicle_kind_name(VehicleKind k) { return k == VehicleKind::bike ? "bike" : "car"; }

const PartDef* CarDef::part(int id) const {
    for (const auto& p : parts)
        if (p.id == id) return &p;
    return nullptr;
}

namespace {

std::vector<int> id_list(const nlohmann::json& v) {
    // Lists are stored as {"ints": [...]} (converter output); -1 ends a list in the original.
    std::vector<int> out;
    if (!v.is_object() || !v.contains("ints") || !v["ints"].is_array()) return out;
    for (const auto& i : v["ints"]) {
        if (!i.is_number_integer() || i.get<int>() < 0) break;
        out.push_back(i.get<int>());
    }
    return out;
}

}  // namespace

namespace {
bool g_parts_kit = false;
}  // namespace

void set_parts_kit(bool on) { g_parts_kit = on; }
bool parts_kit() { return g_parts_kit; }

bool kit_part_id(int id) {
    return (id >= 60 && id < 100) || (id >= 160 && id < 200) || (id >= 1060 && id < 1100) || (id >= 1100 && id < 1200) ||
           (id >= 1200 && id < 1300) ||  // 1140-1199: autoparts.h; 1200-1299: class accessories (parts/library acc_*)
           (id >= kInteriorKitLo && id < kInteriorKitHi) ||  // INTERIOR tab parts (body region)
           (id >= 2300 && id < 2360);  // service parts 2300-2309 (service_parts.py), period parts 2310-2319 (period_parts.py), duty/era 2320-2339, themes 2340-2359 (theme_parts.py)
}

bool has_kit(const CarDef& def) {
    return std::any_of(def.parts.begin(), def.parts.end(), [](const PartDef& p) { return p.kit; });
}

namespace {
std::map<std::string, std::vector<int>> g_hidden_kit_parts;
std::function<bool(const std::string&, const std::string&, const std::string&)> g_part_unlock;

// G3 / G5: car.json (and cars/index.json) "months", "owner_roles", "surprise_owner".
void read_season_owners(const nlohmann::json& j, std::vector<int>& months, std::vector<std::string>& roles, std::string& surprise) {
    if (auto m = j.find("months"); m != j.end() && m->is_array())
        for (const auto& v : *m)
            if (v.is_number_integer() && v.get<int>() >= 1 && v.get<int>() <= 12 &&
                std::find(months.begin(), months.end(), v.get<int>()) == months.end()) months.push_back(v.get<int>());
    if (auto r = j.find("owner_roles"); r != j.end() && r->is_array())
        for (const auto& v : *r) if (v.is_string() && roles.size() < 8) roles.push_back(v.get<std::string>().substr(0, 24));
    if (auto s = j.find("surprise_owner"); s != j.end() && s->is_string()) surprise = s->get<std::string>().substr(0, 24);
}

// D1/G4: locked parts out, their meshes never drawn, rules that named them scrubbed.
void drop_locked_parts(CarDef& def) {
    std::set<int> ids;
    for (const auto& p : def.parts)
        if (!p.unlock.empty() && !part_unlock_open(p.unlock, def.folder, p.name)) {
            ids.insert(p.id);
            if (!p.mesh.empty()) def.hidden_meshes.push_back(p.mesh);
        }
    if (ids.empty()) return;
    std::erase_if(def.parts, [&](const PartDef& p) { return ids.count(p.id) != 0; });
    auto scrub = [&](std::vector<int>& v) { std::erase_if(v, [&](int id) { return ids.count(id) != 0; }); };
    for (auto& p : def.parts) { scrub(p.attach_dep); scrub(p.remove_dep); scrub(p.stands_for); }
}
}

void set_part_unlock_check(std::function<bool(const std::string&, const std::string&, const std::string&)> f) { g_part_unlock = std::move(f); }
bool part_unlock_open(const std::string& unlock, const std::string& folder, const std::string& part) {
    if (unlock.empty()) return true;
    return g_part_unlock ? g_part_unlock(unlock, folder, part) : false;
}

bool apply_parts_kit(const AssetPack& pack, const std::string& folder, CarDef& def, std::string* error) {
    KitDoc kit;  // shipped kit (src/kit.*): records, stands_for and patches to official parts
    if (!load_shipped_kit(pack, folder, kit, error)) return false;
    merge_kit(def, kit);
    if (auto it = g_hidden_kit_parts.find(folder); it != g_hidden_kit_parts.end()) {
        const std::set<int> ids(it->second.begin(), it->second.end());
        for (const auto& p : def.parts)
            if (p.kit && ids.count(p.id) && !p.mesh.empty()) def.hidden_meshes.push_back(p.mesh);
        drop_kit_parts(def, ids);
    }
    return true;
}

void set_hidden_kit_parts(const std::string& folder, std::vector<int> ids) {
    if (ids.empty()) g_hidden_kit_parts.erase(folder);
    else g_hidden_kit_parts[folder] = std::move(ids);
}

std::vector<int> default_factory_colors(const std::string& folder) {
    // chart: 0 Black, 2 Royal Blue, 6 Brick Red, 9 Safety Orange, 12 Olive Drab, 13 Gunmetal Gray, 15 Forest Green,
    // 16 Deep Teal, 17 Lake Blue, 19 Sea Green, 21 Lime, 24 Canary Yellow, 25 Cream, 26 White
    static const std::map<std::string, std::vector<int>> table = {
        {"Mustang", {6, 2, 24, 26, 0, 15, 17}},  {"bronco", {25, 12, 6, 19, 26}},      {"F350", {26, 6, 17, 15, 13}},
        {"f150", {26, 6, 17, 15, 24, 13}},       {"torino", {6, 17, 21, 24, 0, 26}},    {"tbird", {0, 26, 17, 16, 6}},
        {"fairmont", {25, 13, 6, 17, 26}},       {"escort", {26, 6, 2, 13, 24}},       {"ecoline", {26, 17, 25, 15}},
        {"cammod", {6, 26, 2, 0}},               {"cab", {24, 26}},                     {"dbuggy", {9, 21, 24, 2}},
        {"Indycar", {9, 26, 2, 6}},              {"santa", {6, 15, 26}},
    };
    auto it = table.find(folder);
    return it == table.end() ? std::vector<int>{} : it->second;
}

bool mirrored_original(int car_id) {
    static const int ids[] = {0, 4, 6, 8, 20, 21, 23, 31, 33, 37, 60, 88, 127, 1225};
    return std::find(std::begin(ids), std::end(ids), car_id) != std::end(ids);
}

std::string swap_left_right(const std::string& s, bool names) {
    std::string out;
    out.reserve(s.size());
    auto word_char = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; };
    // job text also says "back left wheel": lowercase sides count before a part word
    static const char* const kPartWords[] = {"wheel", "tire", "fender", "door", "headlight", "taillight", "mirror", "rim",
                                             "seat", "window", "quarter", "brake", "exhaust", "muffler", "indicator", "light"};
    for (size_t i = 0; i < s.size();) {
        const bool start = i == 0 || !word_char(s[i - 1]);
        // "Left and Right" names both sides: stays as it is
        for (const char* both : {"Left and Right", "Right and Left", "left and right", "right and left"})
            if (start && s.compare(i, std::strlen(both), both) == 0) {
                out += both;
                i += std::strlen(both);
                goto next;
            }
        if (!names && start) {
            const size_t ln = s.compare(i, 4, "left") == 0 ? 4 : s.compare(i, 5, "right") == 0 ? 5 : 0;
            if (ln && i + ln < s.size() && s[i + ln] == ' ')
                for (const char* w : kPartWords)
                    if (s.compare(i + ln + 1, std::strlen(w), w) == 0) {
                        out += ln == 4 ? "right" : "left";
                        i += ln;
                        goto next;
                    }
        }
        {
        const size_t n = s.compare(i, 4, "Left") == 0 ? 4 : s.compare(i, 5, "Right") == 0 ? 5 : 0;
        const bool whole = n && (i + n == s.size() || !word_char(s[i + n]));
        const bool before_name = n && i + n + 1 < s.size() && s[i + n] == ' ' && std::isupper(static_cast<unsigned char>(s[i + n + 1]));
        if (start && whole && (names || before_name)) {
            out += n == 4 ? "Right" : "Left";
            i += n;
        } else {
            out += s[i++];
        }
        }
    next:;
    }
    return out;
}

bool load_cardef(const AssetPack& pack, const std::string& folder, CarDef& out, std::string& error, bool kit) {
    auto j = pack.load_json("cars/" + folder + "/car.json");
    if (!j) {
        error = "no part list in cars/" + folder + "/car.json";
        return false;
    }
    if (!cardef_from_json(*j, folder, out, error)) return false;
    // Enhanced: a remodeled car (car.json beside its remodel, see remodel_file) brings its own bolt spots,
    // moved onto the new panels. Only bolt positions change, and only where the bolt count matches.
    if (auto [rp, path] = remodel_file(pack, "cars/" + folder + "/car.json"); rp) {
        CarDef re;
        std::string rerr;
        if (auto rj = rp->load_json(path); rj && cardef_from_json(*rj, folder, re, rerr))
            for (auto& d : out.parts)
                if (const PartDef* r = re.part(d.id); r && r->bolts.size() == d.bolts.size()) d.bolts = r->bolts;
    }
    if (kit && g_parts_kit) {
        apply_parts_kit(pack, folder, out);
        // the player's own parts and changes (kit.h); never on the player's own cars (read from that pack)
        if (const AssetPack* o = overlay_pack(); o && takes_overlay(pack, *o)) apply_overlay(*o, folder, out);
        add_auto_parts(pack, out);  // autoparts.h: stance kits by class
        drop_locked_parts(out);     // D1/G4: parts still locked stay out
    }
    swap_part_sides(out, false);
    return true;
}

bool g_swap_sides = true;

void swap_part_sides(CarDef& d, bool kit_only) {
    if (!d.mirror_sides || !g_swap_sides) return;
    for (auto& p : d.parts)
        if (!kit_only || p.kit) p.name = swap_left_right(p.name, true);
}

bool cardef_from_json(const nlohmann::json& doc, const std::string& folder, CarDef& out, std::string& error) {
    const nlohmann::json* j = &doc;
    if (!j->is_object() || !j->contains("parts") || !(*j)["parts"].is_array()) {
        error = "no part list in cars/" + folder + "/car.json";
        return false;
    }
    out = CarDef{};
    out.folder = folder;
    out.name = j->value("name", folder);
    out.id = j->value("id", -1);
    out.min_skill = j->value("min_skill", 0);
    if (j->contains("kind") && (*j)["kind"].is_string()) {
        out.kind_id = kind_profile((*j)["kind"].get<std::string>()).id;
        out.kind = vehicle_kind_from(out.kind_id);
    }
    out.upright = j->value("upright", false);
    if (auto w = j->find("wheels"); w != j->end() && w->is_array())
        for (const auto& e : *w) {
            if (!e.is_object() || !e.contains("node") || !e["node"].is_string()) continue;
            WheelPoint p;
            p.node = e["node"].get<std::string>();
            if (auto a = e.find("at"); a != e.end() && a->is_array() && a->size() == 3)
                for (size_t i = 0; i < 3; ++i) p.at[i] = (*a)[i].is_number() ? (*a)[i].get<float>() : 0.0f;
            p.radius = std::max(0.0f, e.value("radius", 0.0f));
            if (p.radius > 0 && std::isfinite(p.at[0]) && std::isfinite(p.at[1]) && std::isfinite(p.at[2])) out.wheels.push_back(p);
        }
    if (auto h = j->find("hitch"); h != j->end() && h->is_object() && h->contains("at") && (*h)["at"].is_array() && (*h)["at"].size() == 3) {
        out.has_hitch = true;
        for (size_t i = 0; i < 3; ++i) {
            out.hitch[i] = (*h)["at"][i].is_number() ? (*h)["at"][i].get<float>() : 0.0f;
            if (!std::isfinite(out.hitch[i])) out.has_hitch = false;
        }
    }
    if (auto mv = j->find("moves"); mv != j->end()) out.moves = node_moves_from_json(*mv);
    if (auto st = j->find("steers"); st != j->end() && st->is_array()) {  // C1: about 20 degrees to the left
        nlohmann::json arr = nlohmann::json::array();
        for (const auto& w : *st)
            if (w.is_object() && w.contains("node")) arr.push_back({{"node", w["node"]}, {"pivot", w.value("pivot", nlohmann::json::array({0, 0, 0}))}, {"axis", {0, 1, 0}}, {"angle", 0.35}});
        out.steers = node_moves_from_json(arr);
    }
    if (auto ds = j->find("decal_spots"); ds != j->end() && ds->is_array())
        for (const auto& e : *ds)
            if (e.is_string() && out.decal_spots.size() < 200) out.decal_spots.push_back(e.get<std::string>());
    if (auto a = j->find("arch_room"); a != j->end() && a->is_number_integer()) out.arch_room = std::clamp(a->get<int>(), 0, 2);
    if (auto st = j->find("stance"); st != j->end() && st->is_array())
        for (const auto& e : *st)
            if (e.is_string() && out.stance_steps.size() < 8) out.stance_steps.push_back(e.get<std::string>().substr(0, 16));
    if (auto ww = j->find("with_wheel"); ww != j->end() && ww->is_array())
        for (const auto& e : *ww)
            if (e.is_string() && out.with_wheel.size() < 400) out.with_wheel.push_back(e.get<std::string>());
    if (auto in = j->find("interior"); in != j->end() && in->is_array())
        for (const auto& e : *in)
            if (e.is_string() && out.interior.size() < 400) out.interior.push_back(e.get<std::string>());
    if (auto ic = j->find("interior_color"); ic != j->end() && ic->is_number_integer())
        out.interior_color = std::clamp(ic->get<int>(), -1, 255);
    if (j->contains("engine") && (*j)["engine"].is_string()) out.engine = (*j)["engine"].get<std::string>();
    if (auto r = j->find("roof"); r != j->end() && r->is_array())
        for (const auto& e : *r)
            if (e.is_string() && out.roof.size() < 64) out.roof.push_back(e.get<std::string>());
    if (auto z = j->find("paint_zones"); z != j->end() && z->is_object()) {
        static const char* kZones[] = {"roof", "upper", "lower", "stripe", "trim", "wood", "rim", "glass"};
        for (auto it = z->begin(); it != z->end() && out.paint_zones.size() < 400; ++it)
            if (it.value().is_string())
                for (const char* k : kZones)
                    if (it.value().get<std::string>() == k) out.paint_zones[it.key()] = k;
    }
    if (auto g = j->find("stripe_guide"); g != j->end() && g->is_object()) {
        if (auto c = g->find("centre_z"); c != g->end() && c->is_number() && std::isfinite(c->get<float>())) {
            out.has_stripe_centre = true; out.stripe_centre_z = c->get<float>();
        }
        if (auto b = g->find("body_line_y"); b != g->end() && b->is_number() && std::isfinite(b->get<float>())) {
            out.has_body_line = true; out.body_line_y = b->get<float>();
        }
    }
    if (auto fc = j->find("factory_colors"); fc != j->end() && fc->is_array())
        for (const auto& e : *fc)
            if (e.is_number_integer() && e.get<int>() >= 0 && e.get<int>() < 1000 && out.factory_colors.size() < 16) out.factory_colors.push_back(e.get<int>());
    if (out.factory_colors.empty()) out.factory_colors = default_factory_colors(folder);
    if (auto h = j->find("hp"); h != j->end() && h->is_number_integer()) out.hp = std::clamp(h->get<int>(), 0, 3000);
    if (auto sv = j->find("start_view"); sv != j->end() && sv->is_array() && sv->size() == 3 && (*sv)[0].is_number() &&
        (*sv)[1].is_number() && (*sv)[2].is_number()) {
        out.has_start_view = true;
        out.start_view[0] = std::remainder((*sv)[0].get<float>(), 6.2831853f);
        out.start_view[1] = std::clamp((*sv)[1].get<float>(), -0.2f, 1.45f);
        out.start_view[2] = std::clamp((*sv)[2].get<float>(), 1.2f, 6.0f);
    }
    if (auto y = j->find("year"); y != j->end() && y->is_number_integer()) out.year = std::clamp(y->get<int>(), 0, 2030);
    if (auto k = j->find("class"); k != j->end() && k->is_string()) out.cls = k->get<std::string>();
    if (auto u = j->find("unlock"); u != j->end() && u->is_string()) out.unlock = u->get<std::string>().substr(0, 48);
    read_season_owners(*j, out.months, out.owner_roles, out.surprise_owner);
    if (auto ks = j->find("kit_skip"); ks != j->end() && ks->is_object())
        for (const auto& [k, v] : ks->items()) out.kit_skip[k] = v.is_string() ? v.get<std::string>() : std::string("not needed");
    if (auto o = j->find("often"); o != j->end() && o->is_number_integer()) out.often = clamp_often(o->get<int>());
    if (auto en = j->find("enhanced"); en != j->end() && en->is_boolean()) out.enhanced = en->get<bool>();
    if (auto v = j->find("value"); v != j->end() && v->is_number()) out.value = clamp_value(v->get<float>());
    if (auto t = j->find("tags"); t != j->end() && t->is_array())
        for (const auto& e : *t)
            if (e.is_string() && out.tags.size() < 8) out.tags.push_back(e.get<std::string>());
    if (auto a = j->find("about"); a != j->end() && a->is_string()) out.about = a->get<std::string>().substr(0, 150);
    if (auto o = j->find("owners"); o != j->end() && o->is_string()) out.owners = o->get<std::string>().substr(0, 440);
    for (const auto& p : (*j)["parts"]) {
        if (!p.is_object() || !p.contains("record") || !p["record"].is_array()) continue;
        PartDef d;
        for (const auto& f : p["record"]) {
            if (!f.is_object() || !f.contains("tag") || !f.contains("value") || !f["tag"].is_number_integer()) continue;
            const auto& v = f["value"];
            switch (f["tag"].get<int>()) {
                case tag::PD_ID: if (v.is_number_integer()) d.id = v.get<int>(); break;
                case tag::PD_NAME: if (v.is_string()) d.name = v.get<std::string>(); break;
                case tag::PD_CUSTOM: if (v.is_number_integer()) d.custom = v.get<int>() != 0; break;
                case tag::PD_REGION:
                    if (v.is_number_integer() && v.get<int>() >= 1 && v.get<int>() <= 3) d.region = Region(v.get<int>());
                    break;
                case tag::PD_MESHNAME: if (v.is_string()) d.mesh = v.get<std::string>(); break;
                case tag::PD_COSTMIN: if (v.is_number()) d.cost_min = v.get<float>(); break;
                case tag::PD_COSTMAX: if (v.is_number()) d.cost_max = v.get<float>(); break;
                case tag::PD_ATTACHDEP: d.attach_dep = id_list(v); break;
                case tag::PD_REMOVEDEP: d.remove_dep = id_list(v); break;
                case tag::PD_MUTEXCSET: if (v.is_number_integer()) d.mutex = v.get<uint64_t>(); break;
                case tag::PD_AMEA: if (v.is_number_integer()) d.amea = v.get<int>() != 0; break;
                case tag::PD_VIC: if (v.is_number_integer()) d.vic = v.get<int>() != 0; break;
                case tag::PD_SPECIAL: if (v.is_number_integer()) d.special = v.get<int>(); break;
                case tag::PD_BOLT:
                    if (v.is_object() && v.contains("floats") && v["floats"].is_array() && v["floats"].size() == 3) {
                        std::array<float, 3> b{};
                        for (size_t k = 0; k < 3; ++k) b[k] = v["floats"][k].is_number() ? v["floats"][k].get<float>() : 0.f;
                        d.bolts.push_back(b);
                    }
                    break;
                default: break;
            }
        }
        if (p.contains("stands_for") && p["stands_for"].is_array())  // kits and the player's cars (Enhanced)
            for (const auto& v : p["stands_for"])
                if (v.is_number_integer()) d.stands_for.push_back(v.get<int>());
        if (auto ab = p.find("about"); ab != p.end() && ab->is_string()) d.about = ab->get<std::string>().substr(0, 200);
        if (auto ul = p.find("unlock"); ul != p.end() && ul->is_string()) d.unlock = ul->get<std::string>().substr(0, 64);
        if (auto ss = p.find("store_size"); ss != p.end() && ss->is_number_integer()) d.store_size = std::clamp(ss->get<int>(), 0, 3);
        if (auto bt = p.find("bin_turn"); bt != p.end() && bt->is_array() && bt->size() == 2 && (*bt)[0].is_number() && (*bt)[1].is_number()) {
            d.has_bin_turn = true;
            d.bin_turn[0] = std::remainder((*bt)[0].get<float>(), 6.2831853f);
            d.bin_turn[1] = std::clamp((*bt)[1].get<float>(), -1.6f, 1.6f);
        }
        d.sizes = p.value("sizes", false);
        if (auto v = p.find("stance_step"); v != p.end() && v->is_string()) d.stance_step = v->get<std::string>().substr(0, 16);
        if (auto v = p.find("stripe"); v != p.end() && v->is_string()) d.stripe = v->get<std::string>().substr(0, 16);
        if (auto v = p.find("lib"); v != p.end() && v->is_string()) d.lib = v->get<std::string>().substr(0, 64);
        if (auto pf = p.find("perf"); pf != p.end() && pf->is_object()) {
            d.has_perf = true;
            d.perf_hp = std::clamp(pf->value("hp", 0.0f), -0.5f, 1.0f);
            d.perf_handling = std::clamp(pf->value("handling", 0), -20, 20);
            d.perf_looks = std::clamp(pf->value("looks", 0), -20, 20);
        }
        if (d.id >= 0) out.parts.push_back(std::move(d));
    }
    if (out.parts.empty()) {
        error = "car " + folder + " has no parts";
        return false;
    }
    if (const std::string src = doc.value("source", std::string()); mirrored_original(out.id) && src.size() > 4 && src.ends_with(".car"))
        out.mirror_sides = true;  // names swapped once the kit is in (load_cardef), so the kit's own parts match
    return true;
}

std::vector<CarInfo> list_cars(const AssetPack& pack) {
    std::vector<CarInfo> out;
    auto j = pack.load_json("cars/index.json");
    if (!j || !j->is_array()) return out;
    for (const auto& e : *j) {
        if (!e.is_object()) continue;
        CarInfo c;
        c.folder = e.value("folder", std::string());
        c.name = e.value("name", c.folder);
        c.id = e.value("id", -1);
        c.min_skill = e.value("min_skill", 0);
        if (e.contains("kind") && e["kind"].is_string()) {
            c.kind_id = kind_profile(e["kind"].get<std::string>()).id;
            c.kind = vehicle_kind_from(c.kind_id);
        }
        if (auto y = e.find("year"); y != e.end() && y->is_number_integer()) c.year = y->get<int>();
        if (auto k = e.find("class"); k != e.end() && k->is_string()) c.cls = k->get<std::string>();
        if (auto u = e.find("unlock"); u != e.end() && u->is_string()) c.unlock = u->get<std::string>().substr(0, 48);
        read_season_owners(e, c.months, c.owner_roles, c.surprise_owner);
        if (auto o = e.find("often"); o != e.end() && o->is_number_integer()) c.often = clamp_often(o->get<int>());
        if (auto t = e.find("tags"); t != e.end() && t->is_array())
            for (const auto& v : *t)
                if (v.is_string()) c.tags.push_back(v.get<std::string>());
        if (auto en = e.find("enhanced"); en != e.end() && en->is_boolean()) c.enhanced = en->get<bool>();
        if (auto st = e.find("set"); st != e.end() && st->is_string()) c.set = st->get<std::string>();
        if (!c.folder.empty()) out.push_back(std::move(c));
    }
    return out;
}

std::string kind_key(const CarInfo& c) {
    return c.kind_id.empty() || c.kind_id == "car" ? std::string(vehicle_kind_name(c.kind)) : kind_profile(c.kind_id).id;
}

bool original_vehicle(const CarInfo& c) {
    return c.id >= 0 && c.id < 1000 && c.kind == VehicleKind::car && kind_key(c) == "car" && c.set.empty() && !c.enhanced &&
           !buggy_id(c.id) && !shipped_new_car_id(c.id) && !holiday_car_id(c.id) && !shipped_bike_id(c.id) && !shipped_rig_id(c.id);
}

bool enhanced_only(const CarInfo& c) { return !original_vehicle(c); }

bool offroad_vehicle(const CarInfo& c) {
    const std::string k = kind_key(c);
    return k == "atv" || k == "kart" || (k == "bike" && minibike_id(c.id)) || (k == "car" && buggy_id(c.id) && c.enhanced);
}

bool tractor_vehicle(const CarInfo& c) { return kind_key(c) == "tractor"; }

namespace { int g_pick_month = 0; }
void set_pick_month(int month) { g_pick_month = month >= 1 && month <= 12 ? month : 0; }
int pick_month() { return g_pick_month; }

const CarInfo* pick_vehicle(const std::vector<const CarInfo*>& pool, float kind_roll, float roll) {
    // Group by type, in the order the types are listed (cars first); the other types take their share from the
    // bottom of kind_roll, cars get the rest (car + bike: kind_roll under 0.25 = a bike, as before).
    std::vector<std::vector<const CarInfo*>> by;
    std::vector<float> share;
    std::vector<const KindProfile*> prof;
    for (const auto& k : kind_profiles()) {
        std::vector<const CarInfo*> v;
        for (const CarInfo* c : pool)
            if (kind_key(*c) == k.id) v.push_back(c);
        if (v.empty()) continue;
        share.push_back(k.id == "car" ? 0.0f : std::max(0.0f, k.share_in(g_pick_month)));
        prof.push_back(&k);
        by.push_back(std::move(v));
    }
    if (by.empty()) return nullptr;
    size_t pick = 0;
    float lo = 0, hi = 1;  // the slice of kind_roll the chosen type had: what is left of it picks the set (below)
    if (by.size() > 1) {
        float sum = 0;
        for (float s : share) sum += s;
        const float scale = sum > 1.0f ? 1.0f / sum : 1.0f;  // shares over 1 in all: shrink them, no room for cars
        float at = 0;
        int car_group = -1;
        for (size_t i = 0; i < by.size(); ++i)
            if (kind_key(*by[i].front()) == "car") car_group = int(i);
        bool found = false;
        for (size_t i = 0; i < by.size() && !found; ++i) {
            if (int(i) == car_group) continue;
            const float from = at;
            at += share[i] * scale;
            if (kind_roll < at) { pick = i; lo = from; hi = at; found = true; }
        }
        if (!found) {
            pick = car_group >= 0 ? size_t(car_group) : by.size() - 1;
            lo = car_group >= 0 ? at : at - share.back() * scale;
            hi = 1;
        }
    }
    std::vector<const CarInfo*> from = by[pick];
    // Sets inside the type (the 2002-2010 cars): each set present takes its share, the vehicles in no set the rest;
    // only sets (or none) present: they split it by their shares.
    if (const auto& sets = prof[pick]->sets; !sets.empty()) {
        std::vector<std::vector<const CarInfo*>> groups(sets.size() + 1);
        for (const CarInfo* c : from) {
            size_t g = sets.size();
            for (size_t i = 0; i < sets.size(); ++i)
                if (c->set == sets[i].id) g = i;
            groups[g].push_back(c);
        }
        int present = 0;
        float sum = 0;
        for (size_t i = 0; i < groups.size(); ++i)
            if (!groups[i].empty()) { ++present; if (i < sets.size()) sum += sets[i].share; }
        if (present > 1) {
            const float u = hi > lo ? std::clamp((kind_roll - lo) / (hi - lo), 0.0f, 0.9999f) : 0.0f;
            const bool rest = !groups.back().empty();
            const float scale = !rest || sum > 1.0f ? (sum > 0 ? 1.0f / sum : 0.0f) : 1.0f;
            float at = 0;
            size_t g = groups.size() - 1;
            bool found = false;
            for (size_t i = 0; i < sets.size() && !found; ++i) {
                if (groups[i].empty()) continue;
                at += sets[i].share * scale;
                if (u < at) { g = i; found = true; }
            }
            if (!found && !rest)  // rounding: the last set present
                for (size_t i = sets.size(); i-- > 0;)
                    if (!groups[i].empty()) { g = i; break; }
            from = groups[g];
        }
    }
    static constexpr float kWeight[4] = {0.0f, 0.5f, 1.0f, 2.0f};
    float total = 0;
    for (const CarInfo* c : from) total += kWeight[clamp_often(c->often)];
    if (total <= 0) return from[std::min(from.size() - 1, size_t(std::max(0.0f, roll) * float(from.size())))];
    // Everything "as any other": the same pick as an even split (roll * count).
    float at = std::clamp(roll, 0.0f, 1.0f) * total;
    for (const CarInfo* c : from) {
        const float w = kWeight[clamp_often(c->often)];
        if (w > 0 && at < w) return c;
        at -= w;
    }
    for (size_t i = from.size(); i-- > 0;)
        if (kWeight[clamp_often(from[i]->often)] > 0) return from[i];
    return from.back();
}

int clamp_often(int often) { return std::clamp(often, 0, 3); }
float clamp_value(float value) {
    if (!(value == value)) return 1.0f;
    return std::round(std::clamp(value, 0.5f, 2.0f) * 10.0f) / 10.0f;
}
const std::vector<std::string>& vehicle_tags() {
    static const std::vector<std::string> t{"truck", "muscle"};
    return t;
}

const CarInfo* find_car(const std::vector<CarInfo>& cars, int id) {
    for (const auto& c : cars)
        if (c.id == id) return &c;
    return nullptr;
}

}  // namespace gh
