#include "kit_overlay.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>

#include "import.h"
#include "tags.h"
#include "u8path.h"

namespace gh {

namespace fs = std::filesystem;

namespace {

const AssetPack* g_overlay_pack = nullptr;

int record_id(const nlohmann::json& entry) {
    if (!entry.is_object() || !entry.contains("record") || !entry["record"].is_array()) return -1;
    for (const auto& f : entry["record"])
        if (f.is_object() && f.value("tag", -1) == tag::PD_ID && f.contains("value") && f["value"].is_number_integer())
            return f["value"].get<int>();
    return -1;
}

const nlohmann::json* record_field(const nlohmann::json& entry, int t) {
    if (!entry.contains("record") || !entry["record"].is_array()) return nullptr;
    for (const auto& f : entry["record"])
        if (f.is_object() && f.value("tag", -1) == t && f.contains("value")) return &f["value"];
    return nullptr;
}

void set_field(nlohmann::json& entry, int t, const nlohmann::json& v) {
    auto& rec = entry["record"];
    for (auto& f : rec)
        if (f.is_object() && f.value("tag", -1) == t) { f["value"] = v; return; }
    rec.push_back({{"tag", t}, {"value", v}});
}

std::vector<int> ids_of(const nlohmann::json* v) {  // {"ints": [...]} as the converter writes lists
    std::vector<int> out;
    if (!v || !v->is_object() || !v->contains("ints") || !(*v)["ints"].is_array()) return out;
    for (const auto& i : (*v)["ints"]) {
        if (!i.is_number_integer() || i.get<int>() < 0) break;
        out.push_back(i.get<int>());
    }
    return out;
}

nlohmann::json ids_json(const std::vector<int>& ids) {
    if (ids.empty()) return {{"bytes", 0}};
    return {{"ints", ids}, {"floats", std::vector<float>(ids.size(), 0.0f)}};
}

nlohmann::json* find_entry(nlohmann::json& doc, int id) {
    if (!doc.contains("parts") || !doc["parts"].is_array()) return nullptr;
    for (auto& e : doc["parts"])
        if (record_id(e) == id) return &e;
    return nullptr;
}

// cars/<car>/<car>.gltf -> <car>
std::string car_of(const std::string& gltf_rel) {
    if (gltf_rel.rfind("cars/", 0) != 0) return {};
    const auto s = gltf_rel.find('/', 5);
    return s == std::string::npos ? std::string() : gltf_rel.substr(5, s - 5);
}

}  // namespace

std::string overlay_dir(const std::string& car) { return "parts/cars/" + car + "/"; }

void set_overlay_pack(const AssetPack* user) { g_overlay_pack = user; }
const AssetPack* overlay_pack() { return g_overlay_pack; }

nlohmann::json KitOverlay::to_json() const {
    nlohmann::json j;
    j["car"] = car;
    j["about"] = "Player overlay for the Enhanced parts kit (Car Editor); merged after parts/cars/" + car + " in the pack";
    j["parts"] = parts;
    j["removed"] = removed;
    j["patch"] = patch;
    return j;
}

bool overlay_from_json(const nlohmann::json& j, const std::string& car, KitOverlay& out, std::string* error) {
    out = KitOverlay{};
    out.car = car;
    if (!j.is_object()) {
        if (error) *error = "overlay for " + car + " is not an object";
        return false;
    }
    if (j.contains("parts") && j["parts"].is_array())
        for (const auto& p : j["parts"])
            if (record_id(p) >= 0) out.parts.push_back(p);
    if (j.contains("removed") && j["removed"].is_array())
        for (const auto& r : j["removed"])
            if (r.is_number_integer()) out.removed.push_back(r.get<int>());
    if (j.contains("patch") && j["patch"].is_array())
        for (const auto& p : j["patch"])
            if (p.is_object() && p.contains("id") && p["id"].is_number_integer()) out.patch.push_back(p);
    return true;
}

bool load_overlay(const AssetPack& user, const std::string& car, KitOverlay& out, std::string* error) {
    const std::string dir = overlay_dir(car);
    if (car.empty() || !user.exists(dir + "parts.json")) return false;
    auto j = user.load_json(dir + "parts.json");
    if (!j) {
        if (error) *error = dir + "parts.json can't be read";
        return false;
    }
    if (!overlay_from_json(*j, car, out, error)) return false;
    if (user.exists(dir + "parts.gltf"))
        if (auto g = user.load_json(dir + "parts.gltf"); g && g->contains("nodes") && (*g)["nodes"].is_array())
            for (const auto& n : (*g)["nodes"])
                if (n.is_object() && n.contains("mesh") && n.contains("name") && n["name"].is_string())
                    out.meshes.push_back(n["name"].get<std::string>());
    return true;
}

void drop_parts(CarDef& def, const std::set<int>& ids) {
    if (ids.empty()) return;
    std::erase_if(def.parts, [&](const PartDef& p) { return ids.count(p.id) != 0; });
    auto scrub = [&](std::vector<int>& v) { std::erase_if(v, [&](int id) { return ids.count(id) != 0; }); };
    for (auto& p : def.parts) {
        scrub(p.attach_dep);
        scrub(p.remove_dep);
        scrub(p.stands_for);
    }
}

void merge_kit_overlay(CarDef& def, const KitOverlay& ov) {
    if (!ov.parts.empty()) {
        nlohmann::json doc = {{"parts", ov.parts}};
        CarDef add;
        std::string err;
        if (cardef_from_json(doc, def.folder, add, err)) {
            std::map<int, std::vector<int>> stands;
            for (const auto& p : ov.parts)
                if (p.contains("stands_for") && p["stands_for"].is_array())
                    for (const auto& s : p["stands_for"])
                        if (s.is_number_integer()) stands[record_id(p)].push_back(s.get<int>());
            for (auto& p : add.parts) {
                if (!kit_part_id(p.id)) continue;  // official parts are never replaced
                p.kit = true;
                if (auto it = stands.find(p.id); it != stands.end()) p.stands_for = it->second;
                auto it = std::find_if(def.parts.begin(), def.parts.end(), [&](const PartDef& d) { return d.id == p.id; });
                if (it == def.parts.end()) def.parts.push_back(std::move(p));
                else if (it->kit) *it = std::move(p);
            }
        }
    }
    for (const auto& pt : ov.patch) {
        auto it = std::find_if(def.parts.begin(), def.parts.end(), [&](const PartDef& d) { return d.id == pt["id"].get<int>(); });
        if (it == def.parts.end() || it->kit) continue;
        if (pt.contains("mutex") && pt["mutex"].is_number_unsigned()) it->mutex = pt["mutex"].get<uint32_t>();
        if (pt.contains("remove_dep") && pt["remove_dep"].is_array()) {
            it->remove_dep.clear();
            for (const auto& r : pt["remove_dep"])
                if (r.is_number_integer() && def.part(r.get<int>())) it->remove_dep.push_back(r.get<int>());
        }
    }
    std::set<int> gone;
    for (int id : ov.removed)
        if (const PartDef* p = def.part(id); p && p->kit) gone.insert(id);
    drop_parts(def, gone);
}

bool apply_kit_overlay(const AssetPack& pack, const std::string& folder, CarDef& def) {
    const AssetPack* user = overlay_pack();
    if (!user || user == &pack || user->root() == pack.root()) return false;
    KitOverlay ov;
    if (!load_overlay(*user, folder, ov)) return false;
    merge_kit_overlay(def, ov);
    return true;
}

void merge_shipped_kit(nlohmann::json& doc, const nlohmann::json& kit, std::vector<int>* kit_ids) {
    if (!doc.contains("parts") || !doc["parts"].is_array() || !kit.is_object()) return;
    if (kit.contains("parts") && kit["parts"].is_array())
        for (const auto& p : kit["parts"]) {
            const int id = record_id(p);
            if (id < 0 || !kit_part_id(id) || find_entry(doc, id)) continue;
            nlohmann::json e = {{"record", p["record"]}};
            if (p.contains("stands_for") && p["stands_for"].is_array()) e["stands_for"] = p["stands_for"];
            doc["parts"].push_back(std::move(e));
            if (kit_ids) kit_ids->push_back(id);
        }
    if (kit.contains("patch") && kit["patch"].is_array())
        for (const auto& pt : kit["patch"]) {
            if (!pt.is_object() || !pt.contains("id") || !pt["id"].is_number_integer()) continue;
            nlohmann::json* e = find_entry(doc, pt["id"].get<int>());
            if (!e) continue;
            if (pt.contains("mutex") && pt["mutex"].is_number_unsigned()) {
                const nlohmann::json* m = record_field(*e, tag::PD_MUTEXCSET);
                uint32_t v = m && m->is_number_integer() ? m->get<uint32_t>() : 0;
                set_field(*e, tag::PD_MUTEXCSET, v | pt["mutex"].get<uint32_t>());
            }
            if (pt.contains("remove_dep") && pt["remove_dep"].is_array()) {
                std::vector<int> ids = ids_of(record_field(*e, tag::PD_REMOVEDEP));
                for (const auto& r : pt["remove_dep"])
                    if (r.is_number_integer() && find_entry(doc, r.get<int>()) &&
                        std::find(ids.begin(), ids.end(), r.get<int>()) == ids.end())
                        ids.push_back(r.get<int>());
                set_field(*e, tag::PD_REMOVEDEP, ids_json(ids));
            }
            if (pt.contains("amea") && pt["amea"].is_boolean()) set_field(*e, tag::PD_AMEA, pt["amea"].get<bool>() ? 1 : 0);
        }
}

void merge_kit_overlay(nlohmann::json& doc, const KitOverlay& ov, std::set<int>* removed_out) {
    if (!doc.contains("parts") || !doc["parts"].is_array()) return;
    for (const auto& p : ov.parts) {
        const int id = record_id(p);
        if (!kit_part_id(id)) continue;
        nlohmann::json e = {{"record", p["record"]}};
        if (p.contains("stands_for") && p["stands_for"].is_array()) e["stands_for"] = p["stands_for"];
        if (nlohmann::json* have = find_entry(doc, id)) *have = std::move(e);
        else doc["parts"].push_back(std::move(e));
    }
    for (const auto& pt : ov.patch) {
        const int id = pt["id"].get<int>();
        nlohmann::json* e = kit_part_id(id) ? nullptr : find_entry(doc, id);
        if (!e) continue;
        if (pt.contains("mutex") && pt["mutex"].is_number_unsigned()) set_field(*e, tag::PD_MUTEXCSET, pt["mutex"].get<uint32_t>());
        if (pt.contains("remove_dep") && pt["remove_dep"].is_array()) {
            std::vector<int> ids;
            for (const auto& r : pt["remove_dep"])
                if (r.is_number_integer() && find_entry(doc, r.get<int>())) ids.push_back(r.get<int>());
            set_field(*e, tag::PD_REMOVEDEP, ids_json(ids));
        }
    }
    if (removed_out)
        for (int id : ov.removed)
            if (kit_part_id(id) && find_entry(doc, id)) removed_out->insert(id);
}

bool add_overlay_meshes(const AssetPack& pack, const std::string& gltf_rel, Model& out, bool upscaled, bool keep_removed) {
    const AssetPack* user = overlay_pack();
    const std::string car = car_of(gltf_rel);
    if (!user || user == &pack || user->root() == pack.root() || car.empty()) return false;
    KitOverlay ov;
    if (!load_overlay(*user, car, ov)) return false;
    const std::string dir = overlay_dir(car);
    if (!ov.meshes.empty()) {
        Model m;
        std::string err;
        if (load_original_model(*user, dir + "parts.gltf", m, err, upscaled)) {
            std::set<std::string> names;
            for (const auto& p : m.parts) names.insert(p.node);
            std::erase_if(out.parts, [&](const DrawPart& p) { return names.count(p.node) != 0; });
            const uint32_t vbase = uint32_t(out.vertices.size());
            const int tbase = int(out.textures.size());
            out.vertices.insert(out.vertices.end(), m.vertices.begin(), m.vertices.end());
            for (auto& t : m.textures) out.textures.push_back(std::move(t));
            for (auto p : m.parts) {
                p.first += vbase;
                if (p.texture >= 0) p.texture += tbase;
                out.parts.push_back(p);
            }
        }
    }
    // Aftermarket parts stay hidden unless fitted (as add_kit_meshes does), now with the overlay's own flags.
    for (const auto& e : ov.parts) {
        const nlohmann::json* mesh = record_field(e, tag::PD_MESHNAME);
        const nlohmann::json* cust = record_field(e, tag::PD_CUSTOM);
        if (!mesh || !mesh->is_string()) continue;
        const bool custom = cust && cust->is_number_integer() && cust->get<int>() != 0;
        for (auto& p : out.parts)
            if (p.node == mesh->get<std::string>()) p.open_state = custom;
    }
    if (!keep_removed && !ov.removed.empty()) {  // hidden parts' meshes go (the shipped kit names them)
        std::set<std::string> gone;
        if (auto kit = pack.load_json("parts/cars/" + car + "/parts.json"); kit && kit->contains("parts") && (*kit)["parts"].is_array())
            for (const auto& e : (*kit)["parts"])
                if (std::find(ov.removed.begin(), ov.removed.end(), record_id(e)) != ov.removed.end())
                    if (const nlohmann::json* mesh = record_field(e, tag::PD_MESHNAME); mesh && mesh->is_string())
                        gone.insert(mesh->get<std::string>());
        for (const auto& e : ov.parts)  // ...unless an overlay part still uses the mesh
            if (std::find(ov.removed.begin(), ov.removed.end(), record_id(e)) == ov.removed.end())
                if (const nlohmann::json* mesh = record_field(e, tag::PD_MESHNAME); mesh && mesh->is_string())
                    gone.erase(mesh->get<std::string>());
        std::erase_if(out.parts, [&](const DrawPart& p) { return gone.count(p.node) != 0; });
    }
    return true;
}

bool save_overlay(const std::string& user_root, const KitOverlay& ov, const Model* meshes, std::string& error) {
    if (ov.car.empty() || ov.car.find_first_of("/\\") != std::string::npos || ov.car == "." || ov.car == "..") {
        error = "no car named for the overlay";
        return false;
    }
    std::error_code ec;
    const fs::path dir = u8path(user_root) / "parts" / "cars" / u8path(ov.car);
    fs::remove_all(dir, ec);
    if (ov.empty()) return true;
    fs::create_directories(dir, ec);
    if (ec) { error = "can't make " + u8str(dir) + ": " + ec.message(); return false; }
    if (meshes && !ov.meshes.empty()) {
        ImportedModel im;
        for (const auto& name : ov.meshes)
            for (const auto& dp : meshes->parts) {
                if (dp.node != name || dp.count == 0 || size_t(dp.first) + dp.count > meshes->vertices.size()) continue;
                ImportMaterial mat;
                mat.name = dp.rubber ? "Rubber" : "Kit";
                std::copy(dp.color, dp.color + 4, mat.color);
                mat.paint = dp.paint;
                if (dp.texture >= 0 && dp.texture < int(meshes->textures.size())) {
                    mat.image = meshes->textures[size_t(dp.texture)];
                    mat.image_key = "t" + std::to_string(dp.texture);
                }
                im.materials.push_back(std::move(mat));
                ImportMesh mesh;
                mesh.name = name;
                mesh.material = int(im.materials.size()) - 1;
                mesh.verts.assign(meshes->vertices.begin() + dp.first, meshes->vertices.begin() + dp.first + dp.count);
                im.meshes.push_back(std::move(mesh));
                im.pivots[name] = dp.pivot;
                im.axes[name] = dp.axis;
            }
        if (!im.meshes.empty() && !write_car_model(im, u8str(dir), "parts", "overlay " + ov.car, error)) return false;
    }
    const fs::path file = dir / "parts.json", tmp = dir / "parts.json.tmp";
    {
        std::ofstream o(tmp, std::ios::trunc);
        o << ov.to_json().dump(1);
        if (!o) { error = "can't write " + u8str(tmp); return false; }
    }
    fs::rename(tmp, file, ec);
    if (ec) { error = "can't save " + u8str(file) + ": " + ec.message(); return false; }
    return true;
}

bool reset_overlay(const std::string& user_root, const std::string& car, std::string& error) {
    if (car.empty() || car.find_first_of("/\\") != std::string::npos || car == "." || car == "..") {
        error = "no car named";
        return false;
    }
    std::error_code ec;
    const fs::path dir = u8path(user_root) / "parts" / "cars" / u8path(car);
    fs::remove_all(dir, ec);
    if (ec) { error = "can't remove " + u8str(dir) + ": " + ec.message(); return false; }
    return true;
}

}  // namespace gh
