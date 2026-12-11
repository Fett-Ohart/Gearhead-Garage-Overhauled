#include "scene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace gh {

const SceneMarker* Scene::marker(const std::string& n) const {
    for (const auto& m : markers)
        if (m.name == n) return &m;
    return nullptr;
}

std::vector<const SceneMarker*> Scene::car_slots() const {
    std::vector<const SceneMarker*> out;
    for (int i = 1; i < 100; ++i) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "car_%02d", i);
        const SceneMarker* m = marker(buf);
        if (!m) break;
        out.push_back(m);
    }
    return out;
}

float Scene::ground_height(float x, float z, float below, float fallback) const {
    float best = fallback;
    bool found = false;
    const auto& v = model.vertices;
    for (size_t i = 0; i + 2 < v.size(); i += 3) {
        const float* a = v[i].pos; const float* b = v[i + 1].pos; const float* c = v[i + 2].pos;
        // Barycentric test in the x/z plane.
        float d = (b[2] - c[2]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[2] - c[2]);
        if (std::fabs(d) < 1e-6f) continue;  // vertical or degenerate
        float l1 = ((b[2] - c[2]) * (x - c[0]) + (c[0] - b[0]) * (z - c[2])) / d;
        float l2 = ((c[2] - a[2]) * (x - c[0]) + (a[0] - c[0]) * (z - c[2])) / d;
        float l3 = 1 - l1 - l2;
        if (l1 < 0 || l2 < 0 || l3 < 0) continue;
        float y = l1 * a[1] + l2 * b[1] + l3 * c[1];
        if (y <= below && (!found || y > best)) { best = y; found = true; }
    }
    return best;
}

static Vec3 vec(const nlohmann::json& j) { return {j.at(0).get<float>(), j.at(1).get<float>(), j.at(2).get<float>()}; }

bool load_scene(const AssetPack& pack, const std::string& name, Scene& out, std::string& error, bool upscaled) {
    out = Scene{};
    out.name = name;
    std::string dir = "scenes/" + name + "/";
    if (!load_model(pack, dir + name + ".gltf", out.model, error, upscaled)) return false;
    auto info = pack.load_json(dir + "scene.json");
    if (!info) { error = dir + "scene.json: " + pack.error(); return false; }
    try {
        for (const auto& m : info->at("markers"))
            out.markers.push_back({m.at("name").get<std::string>(), vec(m.at("min")), vec(m.at("max")), vec(m.at("center"))});
        out.cameras.clear();
        if (info->contains("cameras"))
            for (const auto& c : info->at("cameras"))
                out.cameras.push_back({c.value("name", std::string()), vec(c.at("position")), vec(c.at("target"))});
    } catch (const std::exception& e) {
        error = dir + "scene.json: " + e.what();
        return false;
    }
    return true;
}

}  // namespace gh
