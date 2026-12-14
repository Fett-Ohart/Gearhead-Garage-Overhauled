#include "kit.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>

#include "editor.h"
#include "tags.h"
#include "u8path.h"

namespace gh {

namespace fs = std::filesystem;

const PartDef* KitDoc::part(int id) const {
    for (const auto& p : parts)
        if (p.id == id) return &p;
    return nullptr;
}

std::string kit_folder(const std::string& car) { return "parts/cars/" + car + "/"; }

nlohmann::json part_record(const PartDef& p) {
    auto ids = [](const std::vector<int>& v) {
        if (v.empty()) return nlohmann::json{{"bytes", 0}};
        return nlohmann::json{{"ints", v}, {"floats", std::vector<float>(v.size(), 0.0f)}};
    };
    nlohmann::json rec = nlohmann::json::array();
    auto add = [&](int t, const nlohmann::json& v) { rec.push_back({{"tag", t}, {"value", v}}); };
    add(tag::PD_ID, p.id);
    add(tag::PD_NAME, p.name);
    add(tag::PD_CUSTOM, p.custom ? 1 : 0);
    add(tag::PD_REGION, int(p.region));
    add(tag::PD_MESHNAME, p.mesh);
    add(tag::PD_COSTMIN, p.cost_min);
    add(tag::PD_COSTMAX, p.cost_max);
    add(tag::PD_ATTACHDEP, ids(p.attach_dep));
    add(tag::PD_REMOVEDEP, ids(p.remove_dep));
    add(tag::PD_MUTEXCSET, p.mutex);
    add(tag::PD_AMEA, p.amea ? 1 : 0);
    add(tag::PD_VIC, 1);
    add(tag::PD_SPECIAL, p.special);
    for (const auto& b : p.bolts) add(tag::PD_BOLT, {{"floats", {b[0], b[1], b[2]}}});
    return rec;
}

nlohmann::json kit_to_json(const KitDoc& doc) {
    nlohmann::json parts = nlohmann::json::array(), patch = nlohmann::json::array();
    for (const auto& p : doc.parts) {
        nlohmann::json e = {{"record", part_record(p)}};
        if (!p.stands_for.empty()) e["stands_for"] = p.stands_for;
        if (!p.about.empty()) e["about"] = p.about;
        if (!p.unlock.empty()) e["unlock"] = p.unlock;
        if (p.has_perf) e["perf"] = {{"hp", p.perf_hp}, {"handling", p.perf_handling}, {"looks", p.perf_looks}};
        if (p.sizes) e["sizes"] = true;
        if (!p.stance_step.empty()) e["stance_step"] = p.stance_step;
        if (!p.stripe.empty()) e["stripe"] = p.stripe;
        if (!p.lib.empty()) e["lib"] = p.lib;
        parts.push_back(std::move(e));
    }
    for (const auto& pt : doc.patches) {
        nlohmann::json e = {{"id", pt.id}};
        if (pt.mutex) e["mutex"] = pt.mutex;
        if (!pt.remove_dep.empty()) e["remove_dep"] = pt.remove_dep;
        if (pt.amea >= 0) e["amea"] = pt.amea != 0;
        if (pt.set) e["set"] = true;
        patch.push_back(std::move(e));
    }
    nlohmann::json j = {{"car", doc.car}, {"about", doc.about}, {"parts", parts}, {"patch", patch}};
    if (!doc.removed.empty()) j["removed"] = doc.removed;
    if (!doc.interior.empty()) j["interior"] = doc.interior;
    return j;
}

void add_patch(std::vector<KitPatch>& patches, const KitPatch& p) {
    auto it = std::find_if(patches.begin(), patches.end(), [&](const KitPatch& q) { return q.id == p.id; });
    if (it == patches.end()) { patches.push_back(p); return; }
    if (p.set) { *it = p; return; }
    it->mutex |= p.mutex;
    for (int r : p.remove_dep)
        if (std::find(it->remove_dep.begin(), it->remove_dep.end(), r) == it->remove_dep.end()) it->remove_dep.push_back(r);
    if (p.amea >= 0) it->amea = p.amea;
}

bool same_part(const PartDef& a, const PartDef& b) {
    return a.stands_for == b.stands_for && a.about == b.about && a.unlock == b.unlock && a.has_perf == b.has_perf &&
           a.perf_hp == b.perf_hp && a.perf_handling == b.perf_handling && a.perf_looks == b.perf_looks && a.sizes == b.sizes &&
           a.stance_step == b.stance_step && a.stripe == b.stripe && a.lib == b.lib && part_record(a) == part_record(b);
}

bool kit_from_json(const nlohmann::json& j, const std::string& car, KitDoc& out, std::string& error) {
    if (!j.is_object() || !j.contains("parts") || !j["parts"].is_array()) { error = "no part list"; return false; }
    KitDoc d;
    d.car = j.value("car", car);
    if (j.contains("about") && j["about"].is_string()) d.about = j["about"].get<std::string>();
    bool any = false;
    for (const auto& p : j["parts"]) any |= p.is_object() && p.contains("record");
    if (any) {
        CarDef add;  // stands_for beside each record is read by cardef_from_json
        if (!cardef_from_json(j, car, add, error)) return false;
        for (auto& p : add.parts) {
            p.kit = true;
            d.parts.push_back(std::move(p));
        }
    }
    if (j.contains("patch") && j["patch"].is_array())
        for (const auto& pt : j["patch"]) {
            if (!pt.is_object() || !pt.contains("id") || !pt["id"].is_number_integer()) continue;
            KitPatch k;
            k.id = pt["id"].get<int>();
            if (pt.contains("mutex") && pt["mutex"].is_number_integer() && pt["mutex"].get<int64_t>() >= 0)
                k.mutex = uint64_t(pt["mutex"].get<int64_t>());
            if (pt.contains("remove_dep") && pt["remove_dep"].is_array())
                for (const auto& r : pt["remove_dep"])
                    if (r.is_number_integer()) k.remove_dep.push_back(r.get<int>());
            if (pt.contains("amea") && pt["amea"].is_boolean()) k.amea = pt["amea"].get<bool>() ? 1 : 0;
            k.set = pt.value("set", false) == true;
            add_patch(d.patches, k);
        }
    if (j.contains("removed") && j["removed"].is_array())
        for (const auto& r : j["removed"])
            if (r.is_number_integer()) d.removed.push_back(r.get<int>());
    if (auto in = j.find("interior"); in != j.end() && in->is_array())
        for (const auto& e : *in)
            if (e.is_string() && d.interior.size() < 400) d.interior.push_back(e.get<std::string>());
    out = std::move(d);
    return true;
}

namespace {

bool load_kit_file(const AssetPack& pack, const std::string& car, KitDoc& out, std::string* error) {
    const std::string rel = kit_folder(car) + "parts.json";
    if (!pack.exists(rel)) return false;
    auto j = pack.load_json(rel);
    std::string err;
    if (!j || !kit_from_json(*j, car, out, err)) {
        if (error) *error = rel + ": " + (j ? err : std::string("can't read"));
        return false;
    }
    return true;
}

void apply_patches(CarDef& def, const std::vector<KitPatch>& patches) {
    for (const auto& pt : patches) {
        auto it = std::find_if(def.parts.begin(), def.parts.end(), [&](const PartDef& d) { return d.id == pt.id; });
        if (it == def.parts.end()) continue;
        if (pt.set) {
            it->mutex = 0;
            it->remove_dep.clear();
        }
        it->mutex |= pt.mutex;
        for (int r : pt.remove_dep)
            if (def.part(r) && std::find(it->remove_dep.begin(), it->remove_dep.end(), r) == it->remove_dep.end())
                it->remove_dep.push_back(r);
        if (pt.amea >= 0) it->amea = pt.amea != 0;
    }
}

const AssetPack* g_overlay = nullptr;

// Enhanced INTERIOR tab: the kit's inside meshes join the car's own list (no doubles)
void add_interior(CarDef& def, const std::vector<std::string>& meshes) {
    for (const auto& m : meshes)
        if (!def.is_interior(m) && def.interior.size() < 400) def.interior.push_back(m);
}

}  // namespace

bool load_shipped_kit(const AssetPack& pack, const std::string& car, KitDoc& out, std::string* error) {
    return load_kit_file(pack, car, out, error);
}

bool load_overlay(const AssetPack& custom, const std::string& car, KitDoc& out, std::string* error) {
    return load_kit_file(custom, car, out, error);
}

void merge_kit(CarDef& def, const KitDoc& kit) {
    for (auto p : kit.parts) {
        if (def.part(p.id) || !kit_part_id(p.id)) continue;  // never replaces an official part
        p.kit = true;
        def.parts.push_back(std::move(p));
    }
    apply_patches(def, kit.patches);
    add_interior(def, kit.interior);
}

void drop_kit_parts(CarDef& def, const std::set<int>& ids) {
    if (ids.empty()) return;
    std::erase_if(def.parts, [&](const PartDef& p) { return p.kit && ids.count(p.id) != 0; });
    auto scrub = [&](std::vector<int>& v) { std::erase_if(v, [&](int id) { return ids.count(id) != 0 && !def.part(id); }); };
    for (auto& p : def.parts) {
        scrub(p.attach_dep);
        scrub(p.remove_dep);
        scrub(p.stands_for);
    }
}

void merge_overlay(CarDef& def, const KitDoc& overlay, bool keep_removed) {
    std::set<int> removed;  // shipped kit parts the player took out (and doesn't give again)
    for (int id : overlay.removed)
        if (const PartDef* p = def.part(id); p && p->kit && !overlay.part(id)) removed.insert(id);
    for (auto p : overlay.parts) {
        if (!kit_part_id(p.id)) continue;
        p.kit = true;
        auto it = std::find_if(def.parts.begin(), def.parts.end(), [&](const PartDef& d) { return d.id == p.id; });
        if (it == def.parts.end()) def.parts.push_back(std::move(p));
        else if (it->kit) *it = std::move(p);  // replaces the shipped kit part, in its place
        // an official part with this id stays as it is
    }
    if (!keep_removed) drop_kit_parts(def, removed);
    // dependencies on parts that are gone
    for (auto& d : def.parts) {
        auto gone = [&](int id) { return def.part(id) == nullptr; };
        if (!d.kit) continue;
        d.attach_dep.erase(std::remove_if(d.attach_dep.begin(), d.attach_dep.end(), gone), d.attach_dep.end());
        d.remove_dep.erase(std::remove_if(d.remove_dep.begin(), d.remove_dep.end(), gone), d.remove_dep.end());
    }
    for (auto& d : def.parts)
        d.remove_dep.erase(std::remove_if(d.remove_dep.begin(), d.remove_dep.end(), [&](int id) { return def.part(id) == nullptr; }),
                           d.remove_dep.end());
    apply_patches(def, overlay.patches);
    add_interior(def, overlay.interior);
}

void set_overlay_pack(const AssetPack* custom) { g_overlay = custom; }
const AssetPack* overlay_pack() { return g_overlay; }

bool takes_overlay(const AssetPack& car_pack, const AssetPack& custom) {
    return &car_pack != &custom && car_pack.root() != custom.root();
}

bool apply_overlay(const AssetPack& custom, const std::string& car, CarDef& def) {
    KitDoc o;
    if (!load_overlay(custom, car, o)) return false;
    merge_overlay(def, o);
    return true;
}

bool load_merged_cardef(const AssetPack& pack, const AssetPack* custom, const std::string& car, CarDef& out,
                        std::string& error) {
    if (!load_cardef(pack, car, out, error, false)) return false;
    KitDoc k;
    if (load_shipped_kit(pack, car, k)) merge_kit(out, k);
    if (custom && takes_overlay(pack, *custom)) apply_overlay(*custom, car, out);
    return true;
}

ImportedModel model_to_meshes(const Model& m, const std::set<std::string>* only) {
    ImportedModel im;
    im.game_units = true;
    for (const auto& dp : m.parts) {
        if (dp.count < 3 || size_t(dp.first) + dp.count > m.vertices.size()) continue;
        if (only && !only->count(dp.node)) continue;
        ImportMaterial mat;
        mat.name = dp.rubber ? "Rubber" : dp.node;
        for (int k = 0; k < 4; ++k) mat.color[k] = dp.color[k];
        mat.paint = dp.paint;
        if (dp.texture >= 0 && dp.texture < int(m.textures.size())) {
            mat.image = m.textures[size_t(dp.texture)];
            mat.image_key = "tex" + std::to_string(dp.texture);
        }
        ImportMesh mesh;
        mesh.name = dp.node;
        mesh.verts.assign(m.vertices.begin() + dp.first, m.vertices.begin() + dp.first + dp.count / 3 * 3);
        mesh.material = int(im.materials.size());
        im.materials.push_back(std::move(mat));
        im.meshes.push_back(std::move(mesh));
        im.pivots[dp.node] = dp.pivot;
        im.axes[dp.node] = dp.axis;
    }
    return im;
}

bool add_overlay_meshes(const AssetPack& pack, const AssetPack& custom, const std::string& gltf_rel, Model& out,
                        bool upscaled, bool keep_removed) {
    if (gltf_rel.rfind("cars/", 0) != 0 || !takes_overlay(pack, custom)) return false;
    const size_t slash = gltf_rel.find('/', 5);
    if (slash == std::string::npos) return false;
    const std::string car = gltf_rel.substr(5, slash - 5);
    KitDoc o;
    if (!load_overlay(custom, car, o)) return false;
    Model add;
    std::string err;
    const std::string rel = kit_folder(car) + "parts.gltf";
    const bool has_mesh = custom.exists(rel) && load_original_model(custom, rel, add, err, upscaled);
    // Official parts' meshes are never taken out.
    std::set<std::string> official;
    {
        CarDef def;
        if (load_cardef(pack, car, def, err, false))
            for (const auto& p : def.parts) official.insert(p.mesh);
    }
    // Nodes to take out: replaced by an overlay node of the same name, or their part was removed (the shipped kit's
    // records name those meshes) and no overlay or other kit part still uses the mesh.
    std::set<std::string> drop;
    for (const auto& p : add.parts) drop.insert(p.node);
    if (!keep_removed && !o.removed.empty()) {
        KitDoc k;
        if (load_shipped_kit(pack, car, k)) {
            std::set<std::string> gone, used;
            for (int id : o.removed)
                if (const PartDef* kp = k.part(id); kp && !o.part(id)) gone.insert(kp->mesh);
            for (const auto& kp : k.parts)
                if (std::find(o.removed.begin(), o.removed.end(), kp.id) == o.removed.end()) used.insert(kp.mesh);
            for (const auto& op : o.parts) used.insert(op.mesh);
            for (const auto& g : gone)
                if (!used.count(g)) drop.insert(g);
        }
    }
    for (const auto& n : official) drop.erase(n);
    std::erase_if(out.parts, [&](const DrawPart& p) { return drop.count(p.node) != 0; });
    if (has_mesh) {
        const uint32_t vbase = uint32_t(out.vertices.size());
        const int tbase = int(out.textures.size());
        out.vertices.insert(out.vertices.end(), add.vertices.begin(), add.vertices.end());
        for (auto& t : add.textures) out.textures.push_back(std::move(t));
        for (auto p : add.parts) {
            if (official.count(p.node)) continue;  // never in place of an official part's mesh
            p.first += vbase;
            if (p.texture >= 0) p.texture += tbase;
            out.parts.push_back(p);
        }
    }
    // Aftermarket parts stay hidden unless fitted (as add_kit_meshes does), now with the overlay's own flags.
    for (const auto& op : o.parts) {
        if (op.mesh.empty() || official.count(op.mesh)) continue;
        for (auto& p : out.parts)
            if (p.node == op.mesh) p.open_state = op.custom;
    }
    return true;
}

bool open_overlay(const std::string& custom_root, const std::string& car, PlayerOverlay& out, std::string* error) {
    out = PlayerOverlay{};
    out.doc.car = car;
    out.doc.about = "The player's own parts for this car (Enhanced): merged after the shipped kit";
    out.meshes.game_units = true;
    AssetPack custom;
    custom.open(custom_root);  // the root is kept even without a MANIFEST yet
    const std::string rel = kit_folder(car) + "parts.json";
    if (!custom.exists(rel)) return true;
    if (!load_overlay(custom, car, out.doc, error)) return false;
    out.doc.car = car;
    if (custom.exists(kit_folder(car) + "parts.gltf")) {
        Model m;
        std::string err;
        if (!load_original_model(custom, kit_folder(car) + "parts.gltf", m, err, false)) {
            if (error) *error = err;
            return false;
        }
        out.meshes = model_to_meshes(m);
    }
    return true;
}

void overlay_put(PlayerOverlay& o, const PartDef& part, const ImportedModel& meshes, const std::vector<KitPatch>& patches) {
    PartDef p = part;
    p.kit = true;
    // the part's old meshes go (by its old mesh name and its new one)
    std::set<std::string> names{p.mesh};
    if (const PartDef* old = o.doc.part(p.id)) names.insert(old->mesh);
    auto it = std::find_if(o.doc.parts.begin(), o.doc.parts.end(), [&](const PartDef& d) { return d.id == p.id; });
    if (it != o.doc.parts.end()) *it = p;
    else o.doc.parts.push_back(p);
    o.doc.removed.erase(std::remove(o.doc.removed.begin(), o.doc.removed.end(), p.id), o.doc.removed.end());
    if (!meshes.meshes.empty()) {
        std::vector<ImportMesh> keep;
        for (auto& m : o.meshes.meshes)
            if (!names.count(m.name)) keep.push_back(std::move(m));
        o.meshes.meshes = std::move(keep);
        const int mbase = int(o.meshes.materials.size());
        for (auto mat : meshes.materials) {
            if (!mat.image_key.empty()) mat.image_key = "p" + std::to_string(p.id) + ":" + mat.image_key;
            o.meshes.materials.push_back(std::move(mat));
        }
        for (auto m : meshes.meshes) {
            m.name = p.mesh;
            if (m.material >= 0) m.material += mbase;
            o.meshes.meshes.push_back(std::move(m));
        }
        for (const auto& [n, v] : meshes.pivots) o.meshes.pivots[p.mesh] = v;
        for (const auto& [n, v] : meshes.axes) o.meshes.axes[p.mesh] = v;
    }
    for (const auto& pt : patches) add_patch(o.doc.patches, pt);
}

void overlay_remove(PlayerOverlay& o, int id) {
    auto it = std::find_if(o.doc.parts.begin(), o.doc.parts.end(), [&](const PartDef& d) { return d.id == id; });
    if (it != o.doc.parts.end()) {
        const std::string mesh = it->mesh;
        o.doc.parts.erase(it);
        o.meshes.meshes.erase(std::remove_if(o.meshes.meshes.begin(), o.meshes.meshes.end(),
                                             [&](const ImportMesh& m) { return m.name == mesh; }), o.meshes.meshes.end());
        for (auto& pt : o.doc.patches)
            pt.remove_dep.erase(std::remove(pt.remove_dep.begin(), pt.remove_dep.end(), id), pt.remove_dep.end());
        for (auto& d : o.doc.parts) {
            d.attach_dep.erase(std::remove(d.attach_dep.begin(), d.attach_dep.end(), id), d.attach_dep.end());
            d.remove_dep.erase(std::remove(d.remove_dep.begin(), d.remove_dep.end(), id), d.remove_dep.end());
            d.stands_for.erase(std::remove(d.stands_for.begin(), d.stands_for.end(), id), d.stands_for.end());
        }
        o.doc.patches.erase(std::remove_if(o.doc.patches.begin(), o.doc.patches.end(), [&](const KitPatch& p) {
            return p.id == id || (!p.mutex && p.remove_dep.empty() && p.amea < 0);
        }), o.doc.patches.end());
        return;
    }
    if (kit_part_id(id) && std::find(o.doc.removed.begin(), o.doc.removed.end(), id) == o.doc.removed.end())
        o.doc.removed.push_back(id);
}

void overlay_take_out(PlayerOverlay& o, int id) {
    if (!kit_part_id(id)) return;
    auto it = std::find_if(o.doc.parts.begin(), o.doc.parts.end(), [&](const PartDef& d) { return d.id == id; });
    if (it != o.doc.parts.end()) {  // the player's version goes (its meshes too, unless another part uses them)
        const std::string mesh = it->mesh;
        o.doc.parts.erase(it);
        if (std::none_of(o.doc.parts.begin(), o.doc.parts.end(), [&](const PartDef& d) { return d.mesh == mesh; }))
            std::erase_if(o.meshes.meshes, [&](const ImportMesh& m) { return m.name == mesh; });
    }
    std::erase_if(o.doc.patches, [&](const KitPatch& p) { return p.id == id; });
    if (std::find(o.doc.removed.begin(), o.doc.removed.end(), id) == o.doc.removed.end()) o.doc.removed.push_back(id);
}

void overlay_restore(PlayerOverlay& o, int id) {
    o.doc.removed.erase(std::remove(o.doc.removed.begin(), o.doc.removed.end(), id), o.doc.removed.end());
}

bool save_overlay(const std::string& custom_root, const PlayerOverlay& o, std::string& error) {
    std::error_code ec;
    const fs::path dir = u8path(custom_root) / "parts" / "cars" / u8path(o.doc.car);
    if (o.doc.car.empty() || o.doc.car.find_first_of("/\\") != std::string::npos || o.doc.car == "." || o.doc.car == "..") {
        error = "no car named for the overlay";
        return false;
    }
    // old files out (pictures are numbered afresh)
    if (fs::exists(dir, ec))
        for (const auto& e : fs::directory_iterator(dir, ec)) {
            const std::string n = u8str(e.path().filename());
            if (n == "parts.json" || n == "parts.gltf" || n == "parts.bin" || (n.rfind("tex", 0) == 0 && n.size() > 4 && n.ends_with(".png")))
                fs::remove(e.path(), ec);
        }
    const bool empty = o.doc.parts.empty() && o.doc.removed.empty() && o.doc.patches.empty();
    if (!empty) {
        fs::create_directories(dir, ec);
        if (ec) { error = "can't make " + u8str(dir) + ": " + ec.message(); return false; }
        bool meshes = false;
        for (const auto& m : o.meshes.meshes) meshes |= !m.verts.empty();
        if (meshes && !write_car_model(o.meshes, u8str(dir), "parts", o.doc.car + " player parts", error)) return false;
        std::ofstream f(dir / "parts.json", std::ios::trunc);
        if (!f) { error = "can't write " + u8str(dir / "parts.json"); return false; }
        f << kit_to_json(o.doc).dump(1);
        if (!f) { error = "can't write " + u8str(dir / "parts.json"); return false; }
    } else if (fs::exists(dir, ec) && fs::is_empty(dir, ec)) {
        fs::remove(dir, ec);
    }
    return write_custom_index(custom_root, error);
}

bool reset_overlay(const std::string& custom_root, const std::string& car, std::string& error) {
    if (car.empty() || car.find_first_of("/\\") != std::string::npos || car == "." || car == "..") {
        error = "no car named";
        return false;
    }
    PlayerOverlay empty;
    empty.doc.car = car;
    return save_overlay(custom_root, empty, error);
}

}  // namespace gh
