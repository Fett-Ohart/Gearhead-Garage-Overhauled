#include "paint.h"

TEST(paint_chart) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    auto c = gh::load_paint_colors(p);
    CHECK(c.size() == 27);  // the original reads 27 colours (0x1b)
    CHECK(gh::pick_paint(27, 0.0f) == 0);
    CHECK(gh::pick_paint(27, 0.999f) == 26);
    CHECK(gh::pick_paint(27, 1.5f) == 26);
    CHECK(gh::pick_paint(0, 0.5f) == 0);
}

TEST(paint_on_body_panels) {
    // Body panels get their real materials from PD_MULTIMAT, so the Mustang's fenders are paintable.
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Model m; std::string err;
    CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", m, err));
    int painted = 0;
    for (const auto& part : m.parts) if (part.paint) ++painted;
    CHECK(painted >= 10);
}
