#include "import.h"

TEST(import_spec_text) {
    gh::SpecFile s;
    std::string err;
    CHECK(gh::parse_spec("Car: \"Test Rod\"\r\nCar3dFile: \"rod.3ds\"\r\nCarID: 1234\r\nCarMinSkill: 7\r\n"
                         "; comment\r\nPart#: 0001\r\nName: \"Block\" Stock\r\nRegion: Engine\r\nMeshName: \"#block\"\r\n"
                         "CostRange: 100, 400\r\nRemoveDep: 0002, 0003\r\nSpecial: block\r\n"
                         "Part#: 1005\r\nName: \"Big Tire\" Custom\r\nRegion: Rgear\r\nMeshName: \"^tire\"\r\n"
                         "CostRange: 10, 5\r\nAttachDep: 0001\r\nMutualExc: 32\r\nVIC: yes\r\n", s, err));
    CHECK(s.name == "Test Rod" && s.model_file == "rod.3ds" && s.id == 1234 && s.min_skill == 4);
    CHECK(s.parts.size() == 2);
    CHECK(s.parts[0].id == 1 && s.parts[0].region == 1 && s.parts[0].special == 1 && s.parts[0].remove.size() == 2);
    CHECK(s.parts[1].custom && s.parts[1].region == 3 && s.parts[1].mutex == 32 && s.parts[1].vic);
    CHECK(s.parts[1].cost_min == 10 && s.parts[1].cost_max == 10);
    CHECK(!gh::parse_spec("nothing here", s, err));
}

TEST(import_obj_and_gltf_fit_the_game) {
    const auto dir = std::filesystem::temp_directory_path() / "gh_import_test";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    {   // a 4 m long box "car" with a bolt, in metres along z (Blender-style)
        std::ofstream o(dir / "box.obj");
        o << "o $body\nv -1 0 -2\nv 1 0 -2\nv 1 1 -2\nv -1 1 -2\nv -1 0 2\nv 1 0 2\nv 1 1 2\nv -1 1 2\n"
             "f 1 2 3 4\nf 5 6 7 8\nf 1 2 6 5\nf 4 3 7 8\no #block\nv 0 0.2 1\nv 0.3 0.2 1\nv 0 0.5 1\nf 9 10 11\n"
             "o bolt1\nv 0.95 0.5 1.9\nv 1 0.5 1.9\nv 1 0.55 1.9\nf 12 13 14\n";
    }
    gh::ImportedModel m;
    gh::SpecFile s;
    std::string err;
    CHECK(gh::load_import(gh::u8str(dir / "box.obj"), m, s, err));
    CHECK(m.game_units);
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (const auto& im : m.meshes)
        for (const auto& v : im.verts)
            for (int k = 0; k < 3; ++k) { lo[k] = std::min(lo[k], v.pos[k]); hi[k] = std::max(hi[k], v.pos[k]); }
    CHECK(std::fabs((hi[0] - lo[0]) - 315.0f) < 0.5f);  // turned to lie along x, Mustang length
    CHECK(std::fabs(lo[1] + 41.15f) < 0.01f);           // on the ground
    CHECK(s.parts.size() == 2);
    int engine = 0;
    for (const auto& p : s.parts) engine += p.region == 1;
    CHECK(engine == 1);
    CHECK(m.bolts.size() == 1 && m.bolts[0].first == "$body");
    // Into a car folder that the game's loaders read.
    const std::string root = gh::u8str(dir / "custom");
    CHECK(gh::write_imported_car(m, s, 1007, root, "box", err));
    gh::AssetPack pack;
    CHECK(pack.open(root));
    gh::CarDef d;
    CHECK(gh::load_cardef(pack, "box", d, err));
    CHECK(d.id == 1007 && d.parts.size() == 2);
    const gh::PartDef* body = nullptr;
    for (const auto& p : d.parts) if (p.mesh == "$body") body = &p;
    CHECK(body && body->bolts.size() == 1);
    gh::Model model;
    CHECK(gh::load_model(pack, "cars/box/box.gltf", model, err));
    CHECK(model.parts.size() == 2);
    CHECK(std::fabs((model.max.x - model.min.x) - 315.0f) < 0.5f);  // the node matrices put the pieces back
    // glTF with an embedded buffer, indices and a parent node with a translation.
    {
        float pos[9] = {0, 0, 0, 2, 0, 0, 0, 1, 0};
        uint16_t idx[4] = {0, 1, 2, 0};
        std::string raw(reinterpret_cast<const char*>(pos), 36);
        raw += std::string(reinterpret_cast<const char*>(idx), 8);
        static const char* b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string enc;
        for (size_t i = 0; i < raw.size(); i += 3) {
            uint32_t n = uint32_t(uint8_t(raw[i])) << 16 | (i + 1 < raw.size() ? uint32_t(uint8_t(raw[i + 1])) << 8 : 0) |
                         (i + 2 < raw.size() ? uint32_t(uint8_t(raw[i + 2])) : 0);
            enc += b64[(n >> 18) & 63];
            enc += b64[(n >> 12) & 63];
            enc += i + 1 < raw.size() ? b64[(n >> 6) & 63] : '=';
            enc += i + 2 < raw.size() ? b64[n & 63] : '=';
        }
        nlohmann::json g = {
            {"asset", {{"version", "2.0"}}}, {"scene", 0}, {"scenes", {{{"nodes", {0}}}}},
            {"nodes", {{{"name", "root"}, {"translation", {10, 0, 0}}, {"children", {1}}}, {{"name", "#crank"}, {"mesh", 0}}}},
            {"meshes", {{{"primitives", {{{"attributes", {{"POSITION", 0}}}, {"indices", 1}}}}}}},
            {"accessors", {{{"bufferView", 0}, {"componentType", 5126}, {"count", 3}, {"type", "VEC3"}},
                           {{"bufferView", 1}, {"componentType", 5123}, {"count", 3}, {"type", "SCALAR"}}}},
            {"bufferViews", {{{"buffer", 0}, {"byteOffset", 0}, {"byteLength", 36}}, {{"buffer", 0}, {"byteOffset", 36}, {"byteLength", 6}}}},
            {"buffers", {{{"byteLength", 44}, {"uri", "data:application/octet-stream;base64," + enc}}}}};
        std::ofstream o(dir / "tri.gltf");
        o << g.dump();
    }
    gh::ImportedModel t;
    CHECK(gh::import_gltf(gh::u8str(dir / "tri.gltf"), t, err));
    CHECK(t.meshes.size() == 1 && t.meshes[0].verts.size() == 3 && t.meshes[0].name == "#crank");
    CHECK(t.meshes[0].verts[1].pos[0] == 12.0f);  // the parent's translation applied
    auto files = gh::importable_files(gh::u8str(dir));
    int found = 0;
    for (const auto& f : files) found += f.ends_with("box.obj") + f.ends_with("tri.gltf");
    CHECK(found == 2);
    std::filesystem::remove_all(dir);
}

// SpecEd's own example cars (GH_SPECED = the unpacked SpecEd folder; skipped when not set).
TEST(import_speced_mustang) {
    const char* sp = std::getenv("GH_SPECED");
    if (!sp) return;
    gh::ImportedModel m;
    gh::SpecFile s;
    std::string err;
    CHECK(gh::load_import(std::string(sp) + "/Data/Cars/Mustang/mustang.spec", m, s, err));
    CHECK(s.name == "1967 Ford Mustang" && s.parts.size() > 40);
    CHECK(m.bolts.size() > 50);
    gh::AssetPack official;
    if (!official.open(assets_dir())) return;
    gh::Model ours;
    CHECK(gh::load_model(official, "cars/Mustang/Mustang.gltf", ours, err));
    // Same size and place as the converted official Mustang (the 3ds is the source of the .car).
    // Every piece both have sits in the same place, up to one shift for the whole car (bounding-box centres).
    auto box_centre = [](auto begin, auto end) {
        gh::Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
        for (auto it = begin; it != end; ++it) {
            lo = {std::min(lo.x, it->pos[0]), std::min(lo.y, it->pos[1]), std::min(lo.z, it->pos[2])};
            hi = {std::max(hi.x, it->pos[0]), std::max(hi.y, it->pos[1]), std::max(hi.z, it->pos[2])};
        }
        return (lo + hi) * 0.5f;
    };
    std::vector<std::pair<gh::Vec3, gh::Vec3>> pairs;
    for (const auto& im : m.meshes) {
        int n_ours = 0, n_them = 0;
        const gh::DrawPart* dp = nullptr;
        for (const auto& p : ours.parts) if (p.node == im.name) { dp = &p; ++n_ours; }
        for (const auto& o : m.meshes) n_them += o.name == im.name;
        if (!dp || n_ours != 1 || n_them != 1) continue;
        pairs.push_back({box_centre(im.verts.begin(), im.verts.end()),
                         box_centre(ours.vertices.begin() + dp->first, ours.vertices.begin() + dp->first + dp->count)});
    }
    gh::Vec3 shift;
    for (const auto& [a, b] : pairs) shift = shift + (b - a);
    shift = shift * (1.0f / float(std::max<size_t>(1, pairs.size())));
    int same = 0, compared = int(pairs.size());
    for (const auto& [a, b] : pairs) same += gh::length(a + shift - b) < 1.0f;
    SDL_Log("speced mustang: %d of %d pieces in the same place", same, compared);
    CHECK(compared > 10 && same == compared);
    // The bolts linked to each piece land where the official car has them.
    gh::CarDef od;
    CHECK(gh::load_cardef(official, "Mustang", od, err));
    int bolts_ok = 0, bolts_all = 0;
    for (const auto& p : od.parts)
        for (const auto& ob : p.bolts) {
            ++bolts_all;
            for (const auto& [parent, at] : m.bolts)
                if (parent == p.mesh && gh::length(at + shift - gh::Vec3{ob[0], ob[1], ob[2]}) < 1.0f) { ++bolts_ok; break; }
        }
    SDL_Log("speced mustang: %d of %d official bolts matched", bolts_ok, bolts_all);
    CHECK(bolts_all > 50 && bolts_ok * 10 >= bolts_all * 9);
}
