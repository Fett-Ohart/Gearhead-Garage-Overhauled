#include "paint.h"

TEST(paint_chart) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    auto c = gh::load_paint_colors(p);
    CHECK(c.size() == gh::kChartColors + gh::extra_paints().size());  // the original reads 27 colours (0x1b); extras follow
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

#include "painttex.h"

TEST(paint_on_texture) {
    gh::PaintTex t;
    t.fill({0, 0, 1});
    auto px = [&](int x, int y) { const uint8_t* p = &t.img.rgba[(size_t(y) * 256 + size_t(x)) * 4]; return std::array<int, 3>{p[0], p[1], p[2]}; };
    CHECK(t.img.width == 256 && px(10, 10) == (std::array<int, 3>{0, 0, 255}));
    t.spray(0.5f, 0.5f, 6, {1, 0, 0});
    CHECK(px(128, 128) == (std::array<int, 3>{255, 0, 0}));
    CHECK(px(140, 128) == (std::array<int, 3>{0, 0, 255}));   // outside the spot
    t.spray(0.0f, 0.0f, 4, {0, 1, 0});                           // wraps round the edges like the texture does
    CHECK(px(255, 255)[1] > 0 && px(0, 0)[1] == 255);
    // A part's square of the texture: two triangles covering u,v 0.25..0.5.
    gh::Model m;
    auto vtx = [](float u, float v) { gh::Vertex w{}; w.uv[0] = u; w.uv[1] = v; return w; };
    m.vertices = {vtx(0.25f, 0.25f), vtx(0.5f, 0.25f), vtx(0.5f, 0.5f), vtx(0.25f, 0.25f), vtx(0.5f, 0.5f), vtx(0.25f, 0.5f)};
    gh::DrawPart dp;
    dp.first = 0;
    dp.count = 6;
    t.fill_part(m, dp, {1, 1, 0});
    CHECK(px(80, 80) == (std::array<int, 3>{255, 255, 0}) && px(120, 120) == (std::array<int, 3>{255, 255, 0}));
    CHECK(px(200, 80) == (std::array<int, 3>{0, 0, 255}));
    // Decal: black is see-through, turned a quarter, tinted.
    gh::Image d;
    d.width = 4; d.height = 2;
    d.rgba.assign(4 * 2 * 4, 0);
    for (int i = 0; i < 4; ++i) { d.rgba[size_t(i) * 4] = d.rgba[size_t(i) * 4 + 1] = d.rgba[size_t(i) * 4 + 2] = 255; d.rgba[size_t(i) * 4 + 3] = 255; }
    gh::PaintTex s;
    s.fill({0, 0, 0});
    gh::Rgb red{1, 0, 0};
    s.stamp(0.5f, 0.5f, d, 1, 0, false, false, &red);  // top row white -> red, bottom row stays
    auto spx = [&](int x, int y) { return int(s.img.rgba[(size_t(y) * 256 + size_t(x)) * 4]); };
    CHECK(spx(127, 127) == 255 && spx(127, 128) == 0);
    s.fill({0, 0, 0});
    s.stamp(0.5f, 0.5f, d, 1, 1, false, false, nullptr);  // turned: 2 wide, 4 tall, the white column on the right
    CHECK(spx(128, 126) == 255 && spx(127, 126) == 0);
    // Saved and loaded as PNG.
    std::string path = (std::filesystem::temp_directory_path() / "gh_painttex_test.png").string();
    CHECK(t.save(path));
    gh::PaintTex u;
    CHECK(u.load(path) && u.img.rgba == t.img.rgba);
    std::filesystem::remove(path);
}

#include "decals.h"
#include "mechanic.h"

TEST(decal_packs) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    auto all = gh::load_decals(p);
    CHECK(all.size() > 20);
    const gh::DecalDef* usa = gh::find_decal(all, 2000);
    CHECK(usa && usa->name == "U.S.A." && usa->price == 5.0f && usa->copies == 10 && !usa->recolor && p.exists(usa->image));
    const gh::DecalDef* skull = gh::find_decal(all, 0);
    CHECK(skull && skull->name == "Skull" && skull->recolor && skull->copies == 5);
    std::vector<gh::OwnedDecal> have;
    gh::add_decals(have, 0, 5);
    gh::add_decals(have, 0, 5);
    CHECK(have.size() == 1 && have[0].copies == 10);
    for (int i = 0; i < 10; ++i) CHECK(gh::use_decal(have, 0));
    CHECK(have.empty() && !gh::use_decal(have, 0));
    // Kept in the save.
    gh::Mechanic m;
    m.name = "Decal";
    gh::add_decals(m.decals, 2000, 10);
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->decals.size() == 1 && back->decals[0].id == 2000 && back->decals[0].copies == 10);
}

TEST(paint_worn_finish) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Model m; std::string err;
    CHECK(gh::load_model(p, "cars/bronco/bronco.gltf", m, err));
    const gh::Rgb red{124 / 256.0f, 18 / 256.0f, 12 / 256.0f};
    gh::PaintTex plain, a, b, c;
    plain.fill(red);
    a.weather(m, red, 0, 7);
    CHECK(a.img.rgba == plain.img.rgba);  // no wear = the plain colour
    auto changed = [&](const gh::PaintTex& t) {
        int n = 0;
        for (size_t i = 0; i < t.img.rgba.size(); i += 4)
            n += std::abs(int(t.img.rgba[i]) - int(plain.img.rgba[i])) + std::abs(int(t.img.rgba[i + 1]) - int(plain.img.rgba[i + 1])) > 12;
        return n;
    };
    a.weather(m, red, 0.35f, 7);
    b.weather(m, red, 0.9f, 7);
    c.weather(m, red, 0.9f, 7);
    CHECK(b.img.rgba == c.img.rgba);  // same seed, same car: same wear
    const int light = changed(a), heavy = changed(b);
    CHECK(light > 200 && heavy > light);
    c.weather(m, red, 0.9f, 8);
    CHECK(c.img.rgba != b.img.rgba);  // another seed puts the rust somewhere else
}

TEST(paint_two_tone) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Model m; std::string err;
    CHECK(gh::load_model(p, "cars/bronco/bronco.gltf", m, err));
    gh::PaintTex t;
    t.fill({0.5f, 0.5f, 0.5f});
    t.fill_band(m, {1, 0, 0}, 0.62f, 1.01f);
    int red = 0, grey = 0;
    for (size_t i = 0; i < t.img.rgba.size(); i += 4) {
        red += t.img.rgba[i] == 255 && t.img.rgba[i + 1] == 0;
        grey += t.img.rgba[i] == 128;
    }
    CHECK(red > 300 && grey > red);  // the roof only: most of the texture keeps its colour
    gh::PaintTex all;
    all.fill({0.5f, 0.5f, 0.5f});
    all.fill_band(m, {1, 0, 0}, -0.01f, 1.01f);
    int all_red = 0;
    for (size_t i = 0; i < all.img.rgba.size(); i += 4) all_red += all.img.rgba[i] == 255 && all.img.rgba[i + 1] == 0;
    CHECK(all_red > red * 2);
}

TEST(paint_camo_and_mud) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Model m; std::string err;
    CHECK(gh::load_model(p, "cars/bronco/bronco.gltf", m, err));
    const gh::Rgb green{74 / 256.0f, 84 / 256.0f, 34 / 256.0f};
    gh::PaintTex plain, camo, muddy;
    plain.fill(green);
    camo.camo(m, green, 3);
    muddy.fill(green);
    muddy.mud(m, 0.6f, 3);
    auto differs = [&](const gh::PaintTex& t) {
        int n = 0;
        for (size_t i = 0; i < t.img.rgba.size(); i += 4)
            n += std::abs(int(t.img.rgba[i]) - int(plain.img.rgba[i])) + std::abs(int(t.img.rgba[i + 1]) - int(plain.img.rgba[i + 1])) > 12;
        return n;
    };
    const int total = int(plain.img.rgba.size() / 4);
    CHECK(differs(camo) > total / 20 && differs(camo) < total * 3 / 4);  // blotches, with the paint showing between them
    CHECK(differs(muddy) > total / 50 && differs(muddy) < total * 3 / 4); // mud low down, clean paint up top
    gh::PaintTex none = plain;
    none.mud(m, 0, 3);
    CHECK(none.img.rgba == plain.img.rgba);  // no mud = untouched
}
