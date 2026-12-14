#include "scene.h"

TEST(scene_carlot) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Scene s; std::string err;
    CHECK(gh::load_scene(p, "carlot", s, err));
    CHECK(err.empty());
    auto slots = s.car_slots();
    CHECK(slots.size() == 12);
    CHECK(s.marker("CamFocus") != nullptr);
    CHECK(s.marker("nope") == nullptr);
    if (slots.empty()) return;
    // The asphalt sits just under the parking slots (y -12.5 after the keyframer placement).
    float g = s.ground_height(slots[0]->center.x, slots[0]->center.z, slots[0]->max.y, 999);
    CHECK(g > -13.f && g < -9.f);
    // Nothing under a point far outside the scene: the fallback comes back.
    CHECK(s.ground_height(1e6f, 1e6f, 0, 42.f) == 42.f);
}

TEST(scene_all_load) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    for (const char* n : {"auction", "carlot", "jybody", "jyengine", "jyrgear"}) {
        gh::Scene s; std::string err;
        bool ok = gh::load_scene(p, n, s, err);
        if (!ok) SDL_Log("scene %s: %s", n, err.c_str());
        CHECK(ok);
    }
    gh::Scene s; std::string err;
    CHECK(!gh::load_scene(p, "nope", s, err) && !err.empty());
}

TEST(scene_junkyard_shelf) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Scene s; std::string err;
    CHECK(gh::load_scene(p, "jyengine", s, err));
    CHECK(s.cameras.size() == 1);
    const gh::SceneMarker* f = s.marker("CamFocus");
    CHECK(f && s.marker("play_01") && s.marker("play_02"));
    if (!f || s.cameras.empty()) return;
    // The camera looks down at the shelf from in front; the top shelf (y 9) is just behind CamFocus.
    CHECK(s.cameras[0].position.y > s.cameras[0].target.y);
    float g = s.ground_height(f->center.x + 20, f->center.z - 20, f->max.y, -999);
    CHECK(g > 8.f && g < 10.f);
}
