#include "model.h"
#include "material.h"

#include "cardef.h"
#include "autoparts.h"
#include "kit.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <stdexcept>

namespace gh {

Mat4 node_move_matrix(const NodeMove& m, float open) {
    open = std::clamp(open, 0.0f, 1.0f);
    return translate(m.slide * open) * translate(m.pivot) * rotate(normalize(m.axis), m.angle * open) * translate(m.pivot * -1.0f);
}

std::vector<NodeMove> node_moves_from_json(const nlohmann::json& j) {
    std::vector<NodeMove> out;
    if (!j.is_array()) return out;
    auto vec = [](const nlohmann::json& e, const char* key, Vec3 def) {
        auto it = e.find(key);
        if (it == e.end() || !it->is_array() || it->size() != 3) return def;
        float v[3];
        for (size_t i = 0; i < 3; ++i) {
            v[i] = (*it)[i].is_number() ? (*it)[i].get<float>() : 0.0f;
            if (!std::isfinite(v[i])) return def;
        }
        return Vec3{v[0], v[1], v[2]};
    };
    for (const auto& e : j) {
        if (!e.is_object() || !e.contains("node") || !e["node"].is_string() || out.size() >= 64) continue;
        NodeMove m;
        m.node = e["node"].get<std::string>();
        m.pivot = vec(e, "pivot", {0, 0, 0});
        m.axis = vec(e, "axis", {0, 0, 1});
        if (length(m.axis) < 1e-4f) m.axis = {0, 0, 1};
        m.angle = std::clamp(e.value("angle", 0.0f), -3.2f, 3.2f);
        if (!std::isfinite(m.angle)) m.angle = 0;
        m.slide = vec(e, "slide", {0, 0, 0});
        out.push_back(std::move(m));
    }
    return out;
}

namespace {
std::string dir_of(const std::string& p) {
    auto s = p.find_last_of('/');
    return s == std::string::npos ? "" : p.substr(0, s + 1);
}
const AssetPack* g_remodels = nullptr;
}  // namespace

void set_remodel_pack(const AssetPack* pack) { g_remodels = pack; }
const AssetPack* remodel_pack() { return g_remodels; }

std::pair<const AssetPack*, std::string> remodel_file(const AssetPack& pack, const std::string& rel) {
    if (!g_remodels || g_remodels == &pack || rel.rfind("cars/", 0) != 0) return {nullptr, {}};
    if (g_remodels->exists("hd/" + rel)) return {g_remodels, "hd/" + rel};   // the player's own (Model Creator)
    if (pack.exists("remodel/" + rel)) return {&pack, "remodel/" + rel};      // shipped Enhanced look
    return {nullptr, {}};
}

bool load_model(const AssetPack& pack, const std::string& gltf_rel, Model& out, std::string& error, bool upscaled) {
    bool ok = false;
    if (auto [rp, path] = remodel_file(pack, gltf_rel); rp && load_original_model(*rp, path, out, error, upscaled)) {
        // remodels (Enhanced only) draw their tires as rubber: dark plain parts of the wheel nodes
        for (auto& p : out.parts)
            p.rubber = p.node.find("wheel") != std::string::npos && p.texture < 0 && !p.paint &&
                       std::max({p.color[0], p.color[1], p.color[2]}) < 0.3f;
        ok = true;
    }
    if (!ok && !load_original_model(pack, gltf_rel, out, error, upscaled)) return false;
    if (parts_kit()) {
        add_kit_meshes(pack, gltf_rel, out, upscaled);
        if (const AssetPack* o = overlay_pack()) add_overlay_meshes(pack, *o, gltf_rel, out, upscaled);  // kit.h
        // parts every vehicle of its class gets (autoparts.h): stance kits made from its wheel spots
        if (gltf_rel.rfind("cars/", 0) == 0) {
            const std::string rest = gltf_rel.substr(5);
            const std::string folder = rest.substr(0, rest.find('/'));
            CarDef d;
            std::string derr;
            if (!folder.empty() && load_cardef(pack, folder, d, derr)) add_auto_meshes(pack, d, out);
        }
    }
    return true;
}

bool add_kit_meshes(const AssetPack& pack, const std::string& gltf_rel, Model& out, bool upscaled) {
    // cars/<car>/<car>.gltf -> parts/cars/<car>/parts.gltf (+ parts.json naming which meshes are upgrades)
    if (gltf_rel.rfind("cars/", 0) != 0) return false;
    const std::string dir = "parts/" + dir_of(gltf_rel);
    if (!pack.exists(dir + "parts.gltf")) return false;
    Model kit;
    std::string err;
    if (!load_original_model(pack, dir + "parts.gltf", kit, err, upscaled)) return false;
    // Upgrades (PD_CUSTOM) are hidden unless fitted, like the car's own custom parts; this also covers
    // upgrades made of the car's own unused meshes (the Mustang's nitrous kit).
    std::vector<std::string> custom;
    if (auto j = pack.load_json(dir + "parts.json"); j && j->contains("parts") && (*j)["parts"].is_array())
        for (const auto& p : (*j)["parts"]) {
            if (!p.is_object() || !p.contains("record") || !p["record"].is_array()) continue;
            std::string mesh;
            bool cust = false;
            for (const auto& f : p["record"]) {
                if (!f.is_object() || !f.contains("value")) continue;
                if (f.value("tag", -1) == 304 && f["value"].is_string()) mesh = f["value"].get<std::string>();
                if (f.value("tag", -1) == 302 && f["value"].is_number_integer()) cust = f["value"].get<int>() != 0;
            }
            if (cust && !mesh.empty()) custom.push_back(mesh);
        }
    const uint32_t vbase = uint32_t(out.vertices.size());
    const int tbase = int(out.textures.size());
    out.vertices.insert(out.vertices.end(), kit.vertices.begin(), kit.vertices.end());
    for (auto& t : kit.textures) out.textures.push_back(std::move(t));
    for (auto p : kit.parts) {  // keeps rubber: hoses, wires and tires use a material named "Rubber"
        p.first += vbase;
        if (p.texture >= 0) p.texture += tbase;
        out.parts.push_back(p);
    }
    for (auto& p : out.parts)
        if (std::find(custom.begin(), custom.end(), p.node) != custom.end()) p.open_state = true;
    return true;
}

namespace {
bool g_geometry_only = false;  // load_model_geometry: the shapes only, no pictures decoded
}  // namespace

bool load_model_geometry(const AssetPack& pack, const std::string& gltf_rel, Model& out) {
    std::string err;
    g_geometry_only = true;
    bool ok = false;
    if (auto [rp, path] = remodel_file(pack, gltf_rel); rp) ok = load_original_model(*rp, path, out, err, false);
    if (!ok) ok = load_original_model(pack, gltf_rel, out, err, false);
    g_geometry_only = false;
    return ok;
}

bool load_original_model(const AssetPack& pack, const std::string& gltf_rel, Model& out, std::string& error, bool upscaled) {
    out = Model{};
    auto j = pack.load_json(gltf_rel);
    if (!j) { error = pack.error(); return false; }
    std::string dir = dir_of(gltf_rel);
    // Car parts that are an alternative copy of a panel (Open Hood, opened doors, custom variants): the
    // game shows the normal copy unless the panel is opened or swapped. From car.json (tag 301 = part
    // name, 302 = 1 for an aftermarket/custom part the stock car doesn't have, 304 = mesh name, 309 = swap groups).
    std::vector<std::string> open_nodes;
    if (pack.exists(dir + "car.json")) {
        if (auto info = pack.load_json(dir + "car.json"); info && info->contains("parts")) {
            // Tag 309 is a bit mask of swap groups: parts sharing a bit are alternatives for the same spot
            // (hood / open hood, door / opened door, stock / custom spoiler). Custom parts are hidden, and of the
            // stock ones the first listed for a spot is the normal one; later ones are hidden.
            uint64_t used_groups = 0;
            for (const auto& part : (*info)["parts"]) {
                std::string name, mesh;
                uint64_t group = 0;
                bool custom = false;
                if (!part.contains("record") || !part["record"].is_array()) continue;
                for (const auto& f : part["record"]) {
                    if (!f.is_object() || !f.contains("tag") || !f.contains("value")) continue;
                    if (f["tag"] == 309 && f["value"].is_number_integer()) group = f["value"].get<uint64_t>();
                    if (f["tag"] == 302 && f["value"].is_number_integer()) custom = f["value"].get<int>() == 1;
                    if (!f["value"].is_string()) continue;
                    if (f["tag"] == 301) name = f["value"].get<std::string>();
                    if (f["tag"] == 304) mesh = f["value"].get<std::string>();
                }
                if (mesh.empty()) continue;
                std::string low = name + " " + mesh;
                for (auto& ch : low) ch = char(std::tolower(static_cast<unsigned char>(ch)));
                bool alternative = custom || (group && (used_groups & group));
                if (!custom) used_groups |= group;
                if (alternative || low.find("open") != std::string::npos) open_nodes.push_back(mesh);
            }
        }
    }
    try {
        const auto& g = *j;
        auto bin = pack.read_bytes(dir + g.at("buffers").at(0).at("uri").get<std::string>());
        if (!bin) { error = pack.error(); return false; }

        // Reads a float accessor (VEC2/VEC3) into a flat array, with bounds checks.
        auto accessor = [&](int idx, int comps) {
            const auto& a = g.at("accessors").at(idx);
            const auto& v = g.at("bufferViews").at(a.at("bufferView").get<int>());
            if (a.at("componentType").get<int>() != 5126) throw std::runtime_error("accessor is not float");
            size_t count = a.at("count").get<size_t>();
            size_t off = v.value("byteOffset", size_t(0)) + a.value("byteOffset", size_t(0));
            size_t bytes = count * comps * 4;
            if (off + bytes > bin->size()) throw std::runtime_error("accessor past end of buffer");
            std::vector<float> f(count * comps);
            std::memcpy(f.data(), bin->data() + off, bytes);
            return f;
        };

        out.name = g.value("scenes", nlohmann::json::array()).empty() ? gltf_rel
                                                                       : g["scenes"][0].value("name", gltf_rel);
        if (g.contains("images"))
            for (const auto& im : g["images"]) {
                std::string rel = dir + im.at("uri").get<std::string>();
                std::optional<Image> img;
                if (!g_geometry_only && upscaled && pack.exists("hd/" + rel)) img = pack.load_image("hd/" + rel);
                if (!g_geometry_only && !img) img = pack.load_image(rel);
                out.textures.push_back(img ? std::move(*img) : Image{});
            }
        std::vector<int> tex_of_texture;  // glTF texture -> image index
        if (g.contains("textures"))
            for (const auto& t : g["textures"]) tex_of_texture.push_back(t.value("source", -1));

        for (const auto& node : g.at("nodes")) {
            if (!node.contains("mesh")) continue;
            Mat4 m;
            if (node.contains("matrix"))
                for (int i = 0; i < 16; ++i) m.m[i] = node["matrix"].at(i).get<float>();
            const auto& mesh = g.at("meshes").at(node["mesh"].get<int>());
            for (const auto& prim : mesh.at("primitives")) {
                const auto& at = prim.at("attributes");
                auto pos = accessor(at.at("POSITION").get<int>(), 3);
                size_t n = pos.size() / 3;
                std::vector<float> nrm = at.contains("NORMAL") ? accessor(at["NORMAL"].get<int>(), 3) : std::vector<float>(n * 3, 0.f);
                std::vector<float> uv = at.contains("TEXCOORD_0") ? accessor(at["TEXCOORD_0"].get<int>(), 2) : std::vector<float>(n * 2, 0.f);
                if (nrm.size() != n * 3 || uv.size() != n * 2) throw std::runtime_error("attribute counts differ");
                if (prim.contains("indices")) {  // indexed triangles (the felt faces): unrolled into the plain list we draw
                    const auto& a = g.at("accessors").at(prim["indices"].get<int>());
                    const auto& v = g.at("bufferViews").at(a.at("bufferView").get<int>());
                    const int ct = a.at("componentType").get<int>();
                    const size_t cnt = a.at("count").get<size_t>(), w = ct == 5125 ? 4 : ct == 5123 ? 2 : ct == 5121 ? 1 : 0;
                    if (!w) throw std::runtime_error("index type not supported");
                    const size_t off = v.value("byteOffset", size_t(0)) + a.value("byteOffset", size_t(0));
                    if (off + cnt * w > bin->size()) throw std::runtime_error("indices past end of buffer");
                    std::vector<float> p2(cnt * 3), n2(cnt * 3), u2(cnt * 2);
                    for (size_t k = 0; k < cnt; ++k) {
                        const auto* q = reinterpret_cast<const uint8_t*>(bin->data()) + off + k * w;
                        size_t ix = w == 4 ? (size_t(q[0]) | size_t(q[1]) << 8 | size_t(q[2]) << 16 | size_t(q[3]) << 24)
                                  : w == 2 ? (size_t(q[0]) | size_t(q[1]) << 8) : size_t(q[0]);
                        if (ix >= n) throw std::runtime_error("index out of range");
                        for (int c = 0; c < 3; ++c) { p2[k * 3 + c] = pos[ix * 3 + c]; n2[k * 3 + c] = nrm[ix * 3 + c]; }
                        u2[k * 2] = uv[ix * 2]; u2[k * 2 + 1] = uv[ix * 2 + 1];
                    }
                    pos.swap(p2); nrm.swap(n2); uv.swap(u2); n = cnt;
                }
                DrawPart part;
                part.node = node.value("name", "");
                part.photo_model = part.node == "model";
                part.open_state = std::find(open_nodes.begin(), open_nodes.end(), part.node) != open_nodes.end();
                part.pivot = m.point({0, 0, 0});
                part.axis = normalize(m.direction({0, 0, 1}));
                part.first = uint32_t(out.vertices.size());
                part.count = uint32_t(n);
                if (prim.contains("material")) {
                    const auto& mat = g.at("materials").at(prim["material"].get<int>());
                    const auto& pbr = mat.value("pbrMetallicRoughness", nlohmann::json::object());
                    if (pbr.contains("baseColorFactor"))
                        for (int i = 0; i < 4; ++i) part.color[i] = pbr["baseColorFactor"].at(i).get<float>();
                    if (pbr.contains("baseColorTexture")) {
                        int t = pbr["baseColorTexture"].at("index").get<int>();
                        if (t >= 0 && t < int(tex_of_texture.size())) part.texture = tex_of_texture[t];
                        if (part.texture >= int(out.textures.size()) || (part.texture >= 0 && out.textures[part.texture].rgba.empty()))
                            part.texture = -1;
                    }
                    part.paint = mat.value("name", "") == "MultiMatPaint";
                    part.rubber = mat.value("name", "") == "Rubber";  // parts kit: matte, no highlight
                    part.material = mat.value("name", "");
                    if (mat.contains("extras") && mat["extras"].is_object() && mat["extras"].contains("gh_material") &&
                        mat["extras"]["gh_material"].is_string()) {  // look 3 material tag (Model Creator finish picker)
                        Material t;
                        if (material_from_name(mat["extras"]["gh_material"].get<std::string>(), t)) part.material_tag = int(t);
                    }
                    if (mat.contains("extras") && mat["extras"].is_object() && mat["extras"].contains("gh_lamp") &&
                        mat["extras"]["gh_lamp"].is_string() && !mat["extras"]["gh_lamp"].get<std::string>().empty())
                        part.glow = true;  // Model Creator lamp (head, tail, brake, marker, reverse): lit at night
                }
                for (size_t i = 0; i < n; ++i) {
                    Vec3 p = m.point({pos[i * 3], pos[i * 3 + 1], pos[i * 3 + 2]});
                    Vec3 q = normalize(m.direction({nrm[i * 3], nrm[i * 3 + 1], nrm[i * 3 + 2]}));
                    out.vertices.push_back({{p.x, p.y, p.z}, {q.x, q.y, q.z}, {uv[i * 2], uv[i * 2 + 1]}});
                    if (!part.photo_model && !part.open_state) {  // only the car as normally shown frames it
                        out.min = {std::min(out.min.x, p.x), std::min(out.min.y, p.y), std::min(out.min.z, p.z)};
                        out.max = {std::max(out.max.x, p.x), std::max(out.max.y, p.y), std::max(out.max.z, p.z)};
                    }
                }
                out.parts.push_back(part);
            }
        }
    } catch (const std::exception& e) {
        error = gltf_rel + ": " + e.what();
        return false;
    }
    if (out.vertices.empty()) { error = gltf_rel + ": no geometry"; return false; }
    if (out.min.x > out.max.x) {  // only a photo model: frame that
        for (const auto& v : out.vertices) {
            out.min = {std::min(out.min.x, v.pos[0]), std::min(out.min.y, v.pos[1]), std::min(out.min.z, v.pos[2])};
            out.max = {std::max(out.max.x, v.pos[0]), std::max(out.max.y, v.pos[1]), std::max(out.max.z, v.pos[2])};
        }
    }
    return true;
}

}  // namespace gh
