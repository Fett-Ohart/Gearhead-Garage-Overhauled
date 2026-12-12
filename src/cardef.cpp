#include "cardef.h"

#include <algorithm>
#include <map>

#include "model.h"
#include "tags.h"

namespace gh {

VehicleKind vehicle_kind_from(const std::string& s) { return s == "bike" ? VehicleKind::bike : VehicleKind::car; }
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
    return (id >= 60 && id < 100) || (id >= 160 && id < 200) || (id >= 1060 && id < 1100);
}

bool has_kit(const CarDef& def) {
    return std::any_of(def.parts.begin(), def.parts.end(), [](const PartDef& p) { return p.kit; });
}

bool apply_parts_kit(const AssetPack& pack, const std::string& folder, CarDef& def, std::string* error) {
    const std::string rel = "parts/cars/" + folder + "/parts.json";
    if (!pack.exists(rel)) return false;
    auto j = pack.load_json(rel);
    if (!j || !j->is_object() || !j->contains("parts") || !(*j)["parts"].is_array()) {
        if (error) *error = rel + ": no part list";
        return false;
    }
    CarDef add;
    std::string err;
    if (!cardef_from_json(*j, folder, add, err)) {
        if (error) *error = rel + ": " + err;
        return false;
    }
    // stands_for sits beside each record (same order as the records with an id)
    std::map<int, std::vector<int>> stands;
    for (const auto& p : (*j)["parts"]) {
        if (!p.is_object() || !p.contains("stands_for") || !p["stands_for"].is_array() || !p.contains("record")) continue;
        int id = -1;
        for (const auto& f : p["record"])
            if (f.is_object() && f.value("tag", -1) == tag::PD_ID && f["value"].is_number_integer()) id = f["value"].get<int>();
        for (const auto& s : p["stands_for"])
            if (s.is_number_integer()) stands[id].push_back(s.get<int>());
    }
    for (auto& p : add.parts) {
        if (def.part(p.id) || !kit_part_id(p.id)) continue;  // never replaces an official part
        p.kit = true;
        if (auto it = stands.find(p.id); it != stands.end()) p.stands_for = it->second;
        def.parts.push_back(std::move(p));
    }
    // Patches to official parts: extra mutex bits (a stock part that now swaps with an upgrade) and parts that
    // must come off first (the roof rack before the roof).
    if (j->contains("patch") && (*j)["patch"].is_array())
        for (const auto& pt : (*j)["patch"]) {
            if (!pt.is_object() || !pt.contains("id") || !pt["id"].is_number_integer()) continue;
            auto it = std::find_if(def.parts.begin(), def.parts.end(), [&](const PartDef& d) { return d.id == pt["id"].get<int>(); });
            if (it == def.parts.end()) continue;
            if (pt.contains("mutex") && pt["mutex"].is_number_unsigned()) it->mutex |= pt["mutex"].get<uint32_t>();
            if (pt.contains("remove_dep") && pt["remove_dep"].is_array())
                for (const auto& r : pt["remove_dep"])
                    if (r.is_number_integer() && def.part(r.get<int>()) &&
                        std::find(it->remove_dep.begin(), it->remove_dep.end(), r.get<int>()) == it->remove_dep.end())
                        it->remove_dep.push_back(r.get<int>());
            if (pt.contains("amea") && pt["amea"].is_boolean()) it->amea = pt["amea"].get<bool>();
        }
    return true;
}

bool load_cardef(const AssetPack& pack, const std::string& folder, CarDef& out, std::string& error, bool kit) {
    auto j = pack.load_json("cars/" + folder + "/car.json");
    if (!j) {
        error = "no part list in cars/" + folder + "/car.json";
        return false;
    }
    if (!cardef_from_json(*j, folder, out, error)) return false;
    // Enhanced: a remodelled car (car.json beside its remodel, see remodel_file) brings its own bolt spots,
    // moved onto the new panels. Only bolt positions change, and only where the bolt count matches.
    if (auto [rp, path] = remodel_file(pack, "cars/" + folder + "/car.json"); rp) {
        CarDef re;
        std::string rerr;
        if (auto rj = rp->load_json(path); rj && cardef_from_json(*rj, folder, re, rerr))
            for (auto& d : out.parts)
                if (const PartDef* r = re.part(d.id); r && r->bolts.size() == d.bolts.size()) d.bolts = r->bolts;
    }
    if (kit && g_parts_kit) apply_parts_kit(pack, folder, out);
    return true;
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
    if (j->contains("kind") && (*j)["kind"].is_string()) out.kind = vehicle_kind_from((*j)["kind"].get<std::string>());
    out.upright = j->value("upright", false);
    if (j->contains("engine") && (*j)["engine"].is_string()) out.engine = (*j)["engine"].get<std::string>();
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
                case tag::PD_MUTEXCSET: if (v.is_number_integer()) d.mutex = v.get<uint32_t>(); break;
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
        if (d.id >= 0) out.parts.push_back(std::move(d));
    }
    if (out.parts.empty()) {
        error = "car " + folder + " has no parts";
        return false;
    }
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
        if (e.contains("kind") && e["kind"].is_string()) c.kind = vehicle_kind_from(e["kind"].get<std::string>());
        if (!c.folder.empty()) out.push_back(std::move(c));
    }
    return out;
}

const CarInfo* pick_vehicle(const std::vector<const CarInfo*>& pool, float kind_roll, float roll) {
    std::vector<const CarInfo*> bikes, cars;
    for (const CarInfo* c : pool) (c->kind == VehicleKind::bike ? bikes : cars).push_back(c);
    const auto& from = bikes.empty() ? cars : cars.empty() ? bikes : kind_roll < kBikeShare ? bikes : cars;
    if (from.empty()) return nullptr;
    return from[std::min(from.size() - 1, size_t(std::max(0.0f, roll) * float(from.size())))];
}

const CarInfo* find_car(const std::vector<CarInfo>& cars, int id) {
    for (const auto& c : cars)
        if (c.id == id) return &c;
    return nullptr;
}

}  // namespace gh
