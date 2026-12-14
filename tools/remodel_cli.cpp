// Remodel helper (no window): the same steps as Model Creator > OPEN "Official: <car>" and MAKE CAR.
//   gh_remodel export <assets> <car folder> <model.json>   official car -> Model Creator model file
//   gh_remodel make <assets> <model.json> <custom root>    model file -> <custom root>/hd/cars/<car>/ (Enhanced model)
//   gh_remodel starter <assets> <bike type 0-6> <model.json>   a Model Creator NEW bike starter (gh::bike_starter_names)
//   gh_remodel accessories <assets> [folder ...]          fits the class accessories of the parts library
//                                                          (parts/library/<id> with "classes") into the kit of every
//                                                          vehicle in the pack they suit (parts/cars/<folder>/)
//   gh_remodel spots <assets> <folder ...>                 prints each vehicle's mount spots with the measured body
//                                                          spots and its classes (JSON)
//   gh_remodel car <assets> <model.json> <custom root>     MAKE CAR for a new model (one car per trim) into
//                                                          <custom root>/cars/, with the job-length check; GH_TRIS=1
//                                                          also lists the triangles of each part; the model's
//                                                          "library" parts (tires and rims) are fitted to each car
// The custom root is <userdata>/custom. Model files can be opened and changed in the Model Creator as usual.
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include "assets.h"
#include "modeler.h"
#include "u8path.h"
#include "editor.h"
#include "kinds.h"
#include "kit.h"
#include "partlib.h"
#include "material.h"
#include "cardef.h"
#include "model.h"
#include <functional>
#include <tuple>
#include <algorithm>
#include <map>

namespace {

// Class accessories into each vehicle's shipped kit (the same fitting as the Model Creator's FIT CARS; the kit is
// opened like an overlay in a scratch folder, so the kit's own parts and meshes go back unchanged).
int fit_accessories(const gh::AssetPack& pack, const std::string& root, std::vector<std::string> only) {
    namespace fs = std::filesystem;
    const auto lib = gh::list_library(pack, nullptr);
    size_t n_acc = 0;
    for (const auto& l : lib) n_acc += !l.classes.empty();
    if (!n_acc) { std::printf("no class accessories in parts/library\n"); return 0; }
    if (only.empty()) {
        const auto idx = pack.load_json("cars/index.json");
        if (idx && idx->is_array())
            for (const auto& e : *idx)
                if (e.is_object() && e.contains("folder") && e["folder"].is_string()) only.push_back(e["folder"].get<std::string>());
    }
    const fs::path scratch = fs::temp_directory_path() / ("gh_acc_" + std::to_string(std::hash<std::string>{}(root) % 100000));
    size_t total = 0, cars = 0;
    for (const auto& folder : only) {
        std::string err;
        gh::CarDef def;
        gh::VehicleMounts mounts;
        if (!gh::load_merged_cardef(pack, nullptr, folder, def, err)) { std::fprintf(stderr, "%s: %s\n", folder.c_str(), err.c_str()); return 1; }
        if (!gh::load_mounts(pack, nullptr, folder, mounts, true)) { std::printf("  %s: no mount spots\n", folder.c_str()); continue; }
        const gh::ClassFit cf = gh::fit_class_accessories(pack, lib, def, mounts);
        if (cf.fitted.empty()) {
            std::printf("  %s: none\n", folder.c_str());
            if (std::getenv("GH_ACC_WHY"))
                for (const auto& [id, why] : cf.skipped) std::printf("      %s: %s\n", id.c_str(), why.c_str());
            continue;
        }
        std::error_code ec;
        fs::remove_all(scratch, ec);
        const fs::path kit = fs::path(root) / "parts" / "cars" / folder, tmp = scratch / "parts" / "cars" / folder;
        fs::create_directories(tmp);
        if (fs::exists(kit))
            for (const auto& e : fs::directory_iterator(kit)) fs::copy_file(e.path(), tmp / e.path().filename(), fs::copy_options::overwrite_existing);
        gh::PlayerOverlay o;
        if (!gh::open_overlay(gh::u8str(scratch), folder, o, &err)) { std::fprintf(stderr, "%s: %s\n", folder.c_str(), err.c_str()); return 1; }
        std::string ids;
        for (const auto& fr : cf.fitted) {
            std::vector<gh::KitPatch> official;  // patches to the kit's own parts go straight into their records
            for (const auto& pt : fr.patches) {
                auto it = std::find_if(o.doc.parts.begin(), o.doc.parts.end(), [&](const gh::PartDef& q) { return q.id == pt.id; });
                if (it == o.doc.parts.end()) { official.push_back(pt); continue; }
                it->mutex |= pt.mutex;
                for (int d : pt.remove_dep)
                    if (std::find(it->remove_dep.begin(), it->remove_dep.end(), d) == it->remove_dep.end()) it->remove_dep.push_back(d);
            }
            gh::overlay_put(o, fr.part, fr.meshes, official);
            // inside accessories (seats, cage, gauges, shifter, steering wheel, CB, dash cam) go on the INTERIOR tab
            // of a vehicle that has one
            const gh::LibPart* lp = nullptr;
            for (const auto& l : lib) if (l.id_hint == fr.part.id || l.name == fr.part.name) lp = &l;
            if (!def.interior.empty() && lp && gh::inside_spot(lp->spot) &&
                std::find(o.doc.interior.begin(), o.doc.interior.end(), fr.part.mesh) == o.doc.interior.end())
                o.doc.interior.push_back(fr.part.mesh);
            ids += " " + std::to_string(fr.part.id);
        }
        if (o.doc.about.empty() || o.doc.about.find("class accessories") == std::string::npos)
            o.doc.about += (o.doc.about.empty() ? "" : "; ") + std::string("class accessories by gh_remodel accessories");
        if (!gh::save_overlay(gh::u8str(scratch), o, err)) { std::fprintf(stderr, "%s: %s\n", folder.c_str(), err.c_str()); return 1; }
        fs::create_directories(kit);
        for (const auto& e : fs::directory_iterator(kit)) {
            const std::string n = gh::u8str(e.path().filename());
            if (n == "parts.json" || n == "parts.gltf" || n == "parts.bin" || (n.rfind("tex", 0) == 0 && n.ends_with(".png"))) fs::remove(e.path());
        }
        for (const auto& e : fs::directory_iterator(tmp)) {  // unlink first: a linked pack's files stay untouched
            fs::remove(kit / e.path().filename(), ec);
            fs::copy_file(e.path(), kit / e.path().filename());
        }
        total += cf.fitted.size();
        ++cars;
        std::printf("  %s: %zu (%zu not suited)%s\n", folder.c_str(), cf.fitted.size(), cf.skipped.size(), ids.c_str());
        if (std::getenv("GH_ACC_WHY"))
            for (const auto& [id, why] : cf.skipped) std::printf("      %s: %s\n", id.c_str(), why.c_str());
    }
    std::error_code ec;
    fs::remove_all(scratch, ec);
    std::printf("class accessories: %zu fitted on %zu vehicles (%zu in the library)\n", total, cars, n_acc);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc >= 3 && std::string(argv[1]) == "materials") {  // gh_remodel materials <assets>: every vehicle part's look 3 material (JSON lines)
        gh::AssetPack pack;
        if (!pack.open(argv[2])) { std::fprintf(stderr, "no asset pack at %s\n", argv[2]); return 1; }
        gh::load_kind_profiles(pack);
        const std::filesystem::path empty = std::filesystem::temp_directory_path() / "gh_materials_empty";
        std::filesystem::create_directories(empty);
        gh::AssetPack none;
        none.open(empty.string());
        gh::set_remodel_pack(&none);  // as Enhanced: the shipped remodels and the parts kit
        gh::set_parts_kit(true);
        std::vector<std::string> folders;
        for (const auto& e : std::filesystem::directory_iterator(std::filesystem::path(argv[2]) / "cars"))
            if (e.is_directory()) folders.push_back(e.path().filename().string());
        std::sort(folders.begin(), folders.end());
        for (const auto& f : folders) {
            gh::Model m;
            std::string err;
            const std::string rel = "cars/" + f + "/" + f + ".gltf";
            if (!pack.exists(rel) || !gh::load_model(pack, rel, m, err, false)) continue;
            if (std::getenv("GH_LIGHTCHECK")) {  // flicker (two parts' faces in one place) and clear glass over an empty cabin
                gh::CarDef d;
                std::string derr;
                const bool have_def = gh::load_cardef(pack, f, d, derr);
                bool clear = false;
                for (const auto& p : m.parts)
                    if (gh::part_material(p) == gh::Material::glass && p.color[1] > 0.45f && p.color[3] > 0.5f) clear = true;
                const bool cabin = have_def && gh::kind_profile(d).interior;
                // faces: key = plane (normal + offset) and a coarse cell of the centroid
                struct Key { int nx, ny, nz, d, cx, cy, cz; bool operator<(const Key& o) const {
                    return std::tie(nx, ny, nz, d, cx, cy, cz) < std::tie(o.nx, o.ny, o.nz, o.d, o.cx, o.cy, o.cz); } };
                struct Tri { size_t part; gh::Vec3 a, b, c; float area; };
                std::map<Key, std::vector<Tri>> seen;
                std::map<std::pair<std::string, std::string>, float> fights;
                auto inside = [](const gh::Vec3& p, const Tri& t, const gh::Vec3& n) {
                    auto side = [&](const gh::Vec3& u, const gh::Vec3& v) { return gh::dot(gh::cross(v - u, p - u), n); };
                    const float e = -0.05f;
                    return side(t.a, t.b) > e && side(t.b, t.c) > e && side(t.c, t.a) > e;
                };
                for (size_t pi = 0; pi < m.parts.size(); ++pi) {
                    const auto& p = m.parts[pi];
                    if (p.open_state || p.photo_model) continue;
                    for (uint32_t k = p.first; k + 2 < p.first + p.count && k + 2 < m.vertices.size(); k += 3) {
                        const float* A = m.vertices[k].pos; const float* B = m.vertices[k + 1].pos; const float* C = m.vertices[k + 2].pos;
                        const gh::Vec3 a{A[0], A[1], A[2]}, b{B[0], B[1], B[2]}, c{C[0], C[1], C[2]};
                        gh::Vec3 n = gh::cross(b - a, c - a);
                        const float area = gh::length(n) * 0.5f;
                        if (area < 4) continue;
                        n = n * (1.0f / (2 * area));
                        const gh::Vec3 ctr = (a + b + c) * (1.0f / 3);
                        const Key key{int(std::lround(n.x * 20)), int(std::lround(n.y * 20)), int(std::lround(n.z * 20)),
                                      int(std::lround(gh::dot(n, ctr) / 0.4f)), int(std::floor(ctr.x / 12)), int(std::floor(ctr.y / 12)),
                                      int(std::floor(ctr.z / 12))};
                        auto& list = seen[key];
                        for (const auto& t : list) {
                            if (t.part == pi || m.parts[t.part].node == p.node) continue;
                            if (inside(ctr, t, n) || inside((t.a + t.b + t.c) * (1.0f / 3), Tri{pi, a, b, c, area}, n)) {
                                auto nm = std::minmax(m.parts[t.part].node, p.node);
                                fights[{nm.first, nm.second}] += std::min(area, t.area);
                                break;
                            }
                        }
                        if (list.size() < 64) list.push_back({pi, a, b, c, area});
                    }
                }
                nlohmann::json j;
                j["car"] = f;
                j["check"] = true;
                j["kind"] = have_def ? d.kind_id : "";
                j["clear_glass"] = clear;
                j["cabin_kind"] = cabin;
                j["interior_parts"] = have_def ? int(d.interior.size()) : -1;
                nlohmann::json fl = nlohmann::json::array();
                for (const auto& [pr, ar] : fights) if (ar > 30) fl.push_back({pr.first, pr.second, int(ar)});
                j["fights"] = fl;
                std::printf("%s\n", j.dump().c_str());
                continue;
            }
            for (const auto& p : m.parts) {
                nlohmann::json j;
                j["car"] = f;
                j["node"] = p.node;
                j["mat"] = p.material;
                j["tag"] = p.material_tag;
                j["look3"] = gh::material_name(gh::part_material(p));
                j["rgb"] = {p.color[0], p.color[1], p.color[2], p.color[3]};
                j["tex"] = p.texture >= 0;
                j["paint"] = p.paint;
                j["glow"] = p.glow;
                j["rubber"] = p.rubber;
                j["tris"] = p.count / 3;
                std::printf("%s\n", j.dump().c_str());
            }
        }
        return 0;
    }
    if (argc >= 4 && std::string(argv[1]) == "spots") {  // gh_remodel spots <assets> <folder ...>: measured mount spots
        gh::AssetPack pack;
        if (!pack.open(argv[2])) { std::fprintf(stderr, "no asset pack at %s\n", argv[2]); return 1; }
        gh::load_kind_profiles(pack);
        nlohmann::json all = nlohmann::json::object();
        for (int i = 3; i < argc; ++i) {
            gh::VehicleMounts m;
            if (!gh::load_mounts(pack, nullptr, argv[i], m, true)) continue;
            nlohmann::json j = gh::mounts_to_json(m);
            j["classes"] = m.classes;
            all[argv[i]] = j;
        }
        std::printf("%s\n", all.dump(1).c_str());
        return 0;
    }
    if (argc >= 3 && std::string(argv[1]) == "accessories") {
        gh::AssetPack pack;
        if (!pack.open(argv[2])) { std::fprintf(stderr, "no asset pack at %s\n", argv[2]); return 1; }
        gh::load_kind_profiles(pack);
        return fit_accessories(pack, argv[2], std::vector<std::string>(argv + 3, argv + argc));
    }
    if (argc != 5) { std::fprintf(stderr, "usage: gh_remodel export|make|car|starter <assets> <a> <b>, gh_remodel accessories <assets> [folder ...]\n"); return 2; }
    const std::string mode = argv[1];
    gh::AssetPack pack;
    if (!pack.open(argv[2])) { std::fprintf(stderr, "no asset pack at %s\n", argv[2]); return 1; }
    gh::load_kind_profiles(pack);  // the pack's vehicle types (data/kinds), so a camper or a semi keeps its "kind"
    std::string err;
    gh::ModelDoc doc;
    if (mode == "ready") {  // gh_remodel ready <assets> <model.json> <out.json>: adds the ready parts named in GH_READY (a;b;c)
        std::ifstream in(argv[3]);
        nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
        if (j.is_discarded() || !gh::model_from_json(j, doc, err)) { std::fprintf(stderr, "%s: %s\n", argv[3], err.c_str()); return 1; }
        gh::ModelCreator mc;
        mc.reset(doc);
        std::string names = std::getenv("GH_READY") ? std::getenv("GH_READY") : "";
        for (size_t a = 0; a <= names.size();) {
            size_t b = names.find(';', a);
            if (b == std::string::npos) b = names.size();
            const std::string n = names.substr(a, b - a);
            if (n == "@interior") std::printf("standard interior: %d parts (%s)\n", mc.add_standard_interior(), mc.status.c_str());
            for (int i : gh::ready_parts_for(mc.doc.kind))
                if (gh::ready_parts()[size_t(i)].name == n) mc.add_ready(i);
            a = b + 1;
        }
        std::ofstream(argv[4]) << gh::model_to_json(mc.doc).dump();
        return 0;
    }
    if (mode == "starter") {
        doc = gh::starter_bike(std::atoi(argv[3]));
        std::ofstream(argv[4]) << gh::model_to_json(doc).dump();
        std::printf("%zu pieces\n", doc.pieces.size());
        return 0;
    }
    if (mode == "export") {
        if (!gh::model_from_car(pack, argv[3], doc, err, true)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        std::ofstream(argv[4]) << gh::model_to_json(doc).dump();
        std::printf("%zu pieces, %zu triangles\n", doc.pieces.size(), gh::model_triangles(doc));
        return 0;
    }
    if (mode == "make") {
        std::ifstream in(argv[3]);
        nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
        if (j.is_discarded() || !gh::model_from_json(j, doc, err)) { std::fprintf(stderr, "bad model: %s\n", err.c_str()); return 1; }
        gh::load_model_images(pack, doc, true);
        size_t tris = 0;
        if (!gh::write_remodel(doc, pack, argv[4], err, &tris)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        std::printf("wrote remodel of %s: %zu triangles\n", doc.source_car.c_str(), tris);
        return 0;
    }
    if (mode == "car") {
        std::ifstream in(argv[3]);
        nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
        if (j.is_discarded() || !gh::model_from_json(j, doc, err)) { std::fprintf(stderr, "bad model: %s\n", err.c_str()); return 1; }
        if (!gh::resolve_piece_pictures(doc, gh::u8str(gh::u8path(argv[3]).parent_path())))
            std::fprintf(stderr, "warning: a picture beside the model can't be read\n");
        const gh::OfficialStats stats = gh::official_stats(pack);
        const int trims = int(doc.trims.size());
        std::vector<std::string> taken;
        for (int t = trims ? 0 : -1; t < trims; ++t) {
            const gh::ModelDoc d = gh::doc_for_trim(doc, t);
            const std::string folder = gh::custom_folder_name(d.name, taken);
            taken.push_back(folder);
            std::string report;
            if (!gh::write_model_car(d, argv[4], folder, 1000 + int(std::hash<std::string>{}(folder) % 8000), err, &stats, &report, &pack)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
            std::printf("%s: %zu triangles, %s\n", folder.c_str(), gh::model_triangles(d), report.c_str());
            if (std::getenv("GH_TRIS")) {
                std::map<std::string, size_t> per;
                for (const auto& p : d.pieces) {
                    size_t n = 0;
                    for (const auto& l : gh::piece_triangles(p)) n += l.size() / 3;
                    per[gh::piece_node(p)] += n;
                }
                for (const auto& [k, n] : per) std::printf("  %6zu %s\n", n, k.c_str());
            }
        }
        return 0;
    }
    std::fprintf(stderr, "unknown mode %s\n", mode.c_str());
    return 2;
}
