#include "model.h"

TEST(model_load_mustang) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Model m; std::string err;
    CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", m, err));
    CHECK(err.empty());
    CHECK(m.vertices.size() == 3849u * 3);                // 3849 triangles, not indexed
    CHECK(!m.parts.empty() && !m.textures.empty());
    size_t sum = 0;
    for (const auto& part : m.parts) {
        CHECK(part.first + part.count <= m.vertices.size());
        CHECK(part.texture < int(m.textures.size()));
        sum += part.count;
    }
    CHECK(sum == m.vertices.size());
    CHECK(m.radius() > 0.f);
    for (const auto& v : m.vertices) {
        float n2 = v.normal[0] * v.normal[0] + v.normal[1] * v.normal[1] + v.normal[2] * v.normal[2];
        if (!(n2 > 0.98f && n2 < 1.02f) && n2 != 0.f) { CHECK(false); break; }
    }
}

TEST(model_bad_input) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Model m; std::string err;
    CHECK(!gh::load_model(p, "cars/nope/nope.gltf", m, err));
    CHECK(!err.empty());
    err.clear();
    CHECK(!gh::load_model(p, "cars/report.json", m, err));  // valid JSON, not a model
    CHECK(!err.empty());
}

// Every converted car must load (GH_FULL=1, slow under sanitizers).
TEST(model_all_cars) {
    if (!std::getenv("GH_FULL")) return;
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    int ok = 0, total = 0;
    for (const auto& d : p.list("cars")) {
        for (const auto& f : p.list("cars/" + d)) {
            if (f.size() < 5 || f.compare(f.size() - 5, 5, ".gltf") != 0) continue;
            ++total;
            gh::Model m; std::string err;
            if (gh::load_model(p, "cars/" + d + "/" + f, m, err)) ++ok;
            else SDL_Log("model fail: %s", err.c_str());
        }
    }
    CHECK(total == 14);  // the official cars (data/cars_removed.txt, data/cars_unofficial.txt)
    CHECK(ok == total);
}
