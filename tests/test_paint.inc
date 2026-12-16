#include "paint.h"

TEST(paint_chart) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    auto c = gh::load_paint_colors(p);
    CHECK(c.size() == gh::kChartColors + gh::extra_paints().size());  // the original reads 27 colors (0x1b); extras follow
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
    CHECK(a.img.rgba == plain.img.rgba);  // no wear = the plain color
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
    int red = 0, gray = 0;
    for (size_t i = 0; i < t.img.rgba.size(); i += 4) {
        red += t.img.rgba[i] == 255 && t.img.rgba[i + 1] == 0;
        gray += t.img.rgba[i] == 128;
    }
    CHECK(red > 300 && gray > red);  // the roof only: most of the texture keeps its color
    gh::PaintTex all;
    all.fill({0.5f, 0.5f, 0.5f});
    all.fill_band(m, {1, 0, 0}, -0.01f, 1.01f);
    int all_red = 0;
    for (size_t i = 0; i < all.img.rgba.size(); i += 4) all_red += all.img.rgba[i] == 255 && all.img.rgba[i + 1] == 0;
    CHECK(all_red > red * 2);
}

#include "paintunlock.h"
#include "pick.h"

TEST(paint_sharper_size_and_resample) {
    // Enhanced paints at 1024 (F1); brush and sticker sizes stay in the original's 256 texels; a picture saved at
    // one size loads at the other.
    gh::PaintTex::set_size(1024);
    gh::PaintTex t;
    t.fill({1, 0, 0});
    CHECK(t.img.width == 1024 && t.img.height == 1024);
    t.spray(0.5f, 0.5f, 6, {0, 0, 1});  // 6 original texels = 24 here
    auto blue = [&](int x, int y) { return t.img.rgba[(size_t(y) * size_t(t.img.width) + size_t(x)) * 4 + 2] > 200; };
    CHECK(blue(512, 512) && blue(512 + 12, 512) && !blue(512 + 30, 512));
    const std::string path = (std::filesystem::temp_directory_path() / "gh_paint_1024.png").string();
    CHECK(t.save(path));
    gh::PaintTex::set_size(256);
    gh::PaintTex small;
    CHECK(small.load(path) && small.img.width == 256);
    const uint8_t* c = &small.img.rgba[(size_t(128) * 256 + 128) * 4];
    CHECK(c[2] > 200 && c[0] < 60);
    CHECK(small.save(path));
    gh::PaintTex::set_size(1024);
    gh::PaintTex big;
    CHECK(big.load(path) && big.img.width == 1024);
    const uint8_t* d = &big.img.rgba[(size_t(512) * 1024 + 512) * 4];
    CHECK(d[2] > 200);
    big.fit();
    CHECK(big.img.width == 1024);
    gh::PaintTex::set_size(256);
    big.fit();
    CHECK(big.img.width == 256);
    std::filesystem::remove(path);
}

TEST(paint_names_and_mirror_spot) {
    CHECK(gh::paint_name(0) == "Black" && gh::paint_name(26) == "White" && gh::paint_name(6) == "Brick Red");
    CHECK(gh::paint_name(gh::kChartColors) == "Barn Red");
    CHECK(gh::paint_name(9999).empty());
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Model m; std::string err;
    CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", m, err));
    float uv[2] = {-1, -1};
    const int hit = gh::nearest_uv(m, m.center(), [](const gh::DrawPart& d) { return d.paint; }, uv);
    CHECK(hit >= 0 && m.parts[size_t(hit)].paint && uv[0] >= -0.01f && uv[0] <= 1.01f);
}

TEST(paint_finish_unlocks_and_costs) {
    gh::Mechanic m;
    CHECK(gh::finish_open(m, gh::kSatin) && gh::finish_open(m, gh::kMetallic) && gh::finish_open(m, gh::kMatte));
    CHECK(!gh::finish_open(m, gh::kCandy) && !gh::finish_open(m, gh::kChrome) && !gh::finish_open(m, gh::kShift) &&
          !gh::finish_open(m, gh::kGlow) && !gh::finish_open(m, gh::kPrism) && !gh::finish_open(m, gh::kPatina) &&
          !gh::finish_open(m, gh::kFrost) && !gh::finish_open(m, gh::kPearl));
    m.skill = 2;
    CHECK(gh::finish_open(m, gh::kFrost) && !gh::finish_open(m, gh::kBrushed));
    m.skill = 4;
    CHECK(gh::finish_open(m, gh::kBrushed) && gh::finish_open(m, gh::kChrome));
    m.set_job_done(109);
    m.set_job_done(142);
    CHECK(gh::finish_open(m, gh::kCandy) && gh::finish_open(m, gh::kPrism));
    m.stats["rat_rods"] = 1;
    CHECK(gh::finish_open(m, gh::kPatina));
    for (int i = 0; i < 27; ++i) m.stats["color:" + std::to_string(i)] = 1;
    m.stats["graveyard_paint"] = 1;
    gh::award_badges(m, {}, "2026-12-13");
    CHECK(gh::finish_open(m, gh::kShift) && gh::finish_open(m, gh::kGlow));
    gh::Mechanic s;
    s.sandbox = true;
    for (int f = 0; f < gh::kFinishCount; ++f) CHECK(gh::finish_open(s, f));
    CHECK(gh::finish_cost(gh::kGloss, false) == 0 && gh::finish_cost(gh::kChrome, false) > gh::finish_cost(gh::kSatin, false));
    CHECK(gh::finish_cost(gh::kChrome, true) < gh::finish_cost(gh::kChrome, false));
    CHECK(std::string(gh::finish_label(gh::kPatina)) == "Patina" && gh::finish_hint(gh::kShift) == "???");
    CHECK(gh::paint_booth_in_game());  // shop growth: the Paint Booth is a Shop Plans step
}

TEST(paint_slots_saved) {
    gh::OwnedCar c;
    CHECK(c.paint2 == -1 && c.paint3 == -1 && !c.look.any());
    gh::Mechanic m;
    c.car_id = 4;
    c.paint2 = 12; c.paint3 = 0;
    c.look.rim = 5; c.look.rim_special = 4; c.look.strips = true; c.look.blackout = true;
    c.look.tint = 2; c.look.bay = 9; c.look.bay_chrome = true; c.look.glow = 20;
    m.cars.push_back(c);
    gh::OwnedCar plain;
    plain.car_id = 5;
    m.cars.push_back(plain);
    auto back = gh::Mechanic::from_json(nlohmann::json::parse(m.to_json().dump()));
    CHECK(back.has_value());
    if (!back || back->cars.size() != 2) { CHECK(false); return; }
    CHECK(back->cars[0].paint2 == 12 && back->cars[0].paint3 == 0);
    CHECK(back->cars[0].look == c.look);
    CHECK(!back->cars[1].look.any() && back->cars[1].paint2 == -1);
    CHECK(!m.to_json()["cars"][1].contains("look"));  // stock cars save nothing new
}

TEST(paint_styles_and_masking_tape) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Model m; std::string err;
    CHECK(gh::load_model(p, "cars/bronco/bronco.gltf", m, err));
    auto count = [](const gh::PaintTex& t, uint8_t r, uint8_t g, uint8_t b) {
        int n = 0;
        for (size_t i = 0; i < t.img.rgba.size(); i += 4)
            n += t.img.rgba[i] == r && t.img.rgba[i + 1] == g && t.img.rgba[i + 2] == b;
        return n;
    };
    for (int s = 0; s < int(gh::PaintTex::Style::count); ++s) {
        CHECK(std::string(gh::PaintTex::style_name(gh::PaintTex::Style(s))).size() > 2);
        gh::PaintTex t;
        t.fill({0.5f, 0.5f, 0.5f});
        const gh::Image plain = t.img;
        t.style(m, gh::PaintTex::Style(s), {0.5f, 0.5f, 0.5f}, {1, 1, 1}, {0, 0, 0});
        int changed = 0;
        for (size_t i = 0; i < t.img.rgba.size(); ++i) changed += t.img.rgba[i] != plain.rgba[i];
        CHECK(changed > 50);  // every style paints something on the car
    }
    // With a stripe guide the racing stripes still go on, and the same call twice gives the same picture.
    gh::PaintTex a, b;
    a.fill({0, 0, 1}); b.fill({0, 0, 1});
    gh::PaintTex::StyleGuide g;
    a.style(m, gh::PaintTex::Style::stripes, {0, 0, 1}, {1, 1, 1}, {0, 0, 0}, g);
    b.style(m, gh::PaintTex::Style::stripes, {0, 0, 1}, {1, 1, 1}, {0, 0, 0}, g);
    CHECK(a.img.rgba == b.img.rgba);
    CHECK(count(a, 255, 255, 255) > 50);
    // Masking tape: a taped panel keeps its paint through a whole-car fill.
    std::string node;
    for (const auto& dp : m.parts) if (dp.paint && dp.count >= 24) { node = dp.node; break; }
    CHECK(!node.empty());
    gh::PaintTex t;
    t.fill({0, 1, 0});
    const gh::Image before = t.img;
    t.fill_band(m, {1, 0, 0}, -0.01f, 1.01f);
    t.keep_taped(before, m, {node});
    const std::vector<uint8_t> mask = t.part_mask(m, node);
    int kept = 0, in_mask = 0;
    for (size_t i = 0; i < mask.size(); ++i)
        if (mask[i]) { ++in_mask; kept += t.img.rgba[i * 4] == 0 && t.img.rgba[i * 4 + 1] == 255; }
    CHECK(in_mask > 0 && kept == in_mask);
    CHECK(count(t, 255, 0, 0) > 300);  // the rest took the new color
}

#include "carlook.h"

TEST(paint_extras_part_looks) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Model m; std::string err;
    CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", m, err));
    int rims = 0, glass = 0, strips = 0, bay = 0;
    for (const auto& dp : m.parts) {
        const gh::LookClass c = gh::look_class(dp, nullptr);
        rims += c == gh::LookClass::rim; glass += c == gh::LookClass::glass;
        strips += c == gh::LookClass::strip; bay += c == gh::LookClass::bay;
        if (dp.paint || dp.rubber) CHECK(c == gh::LookClass::other);  // paint and tires are never touched
    }
    CHECK(rims >= 4 && glass >= 2 && strips >= 1 && bay >= 1);
    const std::vector<gh::Rgb> chart = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    CHECK(gh::build_part_looks(m, nullptr, {}, {1, 1, 1}, chart).empty());  // stock: nothing to change
    gh::CarLook l;
    l.rim = 1; l.strips = true; l.tint = 3; l.bay_chrome = true;
    CHECK(l.any());
    const auto looks = gh::build_part_looks(m, nullptr, l, {0.2f, 0.3f, 0.4f}, chart);
    CHECK(looks.size() == m.parts.size());
    for (size_t k = 0; k < m.parts.size(); ++k) {
        const gh::LookClass c = gh::look_class(m.parts[k], nullptr);
        if (c == gh::LookClass::rim) CHECK(looks[k].mode > 0 && looks[k].color[1] == 1.0f);
        if (c == gh::LookClass::strip) CHECK(looks[k].mode == 2 && looks[k].color[2] == 0.4f);
        if (c == gh::LookClass::bay) CHECK(looks[k].finish == 8);
        if (c == gh::LookClass::other) CHECK(looks[k].mode == 0);
    }
    // the editors' tags win over the guess
    gh::CarDef def;
    for (const auto& dp : m.parts) if (dp.paint) { def.paint_zones[dp.node] = "trim"; break; }
    gh::DrawPart plain;
    plain.node = "$mystery";
    plain.color[0] = 0.2f; plain.color[1] = 0.5f; plain.color[2] = 0.1f;
    CHECK(gh::look_class(plain, nullptr) == gh::LookClass::other);
    def.paint_zones["$mystery"] = "rim";
    CHECK(gh::look_class(plain, &def) == gh::LookClass::rim);
    // unlocks
    gh::Mechanic mech;
    CHECK(gh::look_open(mech, gh::LookOption::rim_color) && gh::look_open(mech, gh::LookOption::tint));
    CHECK(!gh::look_open(mech, gh::LookOption::blackout) && !gh::look_open(mech, gh::LookOption::underglow));
    mech.skill = 3;
    CHECK(gh::look_open(mech, gh::LookOption::blackout) && gh::look_open(mech, gh::LookOption::bay) && gh::look_open(mech, gh::LookOption::rim_gold));
    mech.sandbox = true;
    CHECK(gh::look_open(mech, gh::LookOption::underglow));
    // the underglow pad: a lit middle and a dark edge
    const gh::Model pad = gh::underglow_model();
    CHECK(pad.parts.size() == 1 && pad.parts[0].glow && pad.textures.size() == 1);
    const gh::Image& im = pad.textures[0];
    CHECK(im.rgba[size_t(32 * 64 + 32) * 4 + 3] > 240 && im.rgba[3] < 10);
    // saved with the car
    gh::OwnedCar oc;
    oc.look = l;
    CHECK(oc.look == l);
}

TEST(paint_mixer_badge_and_factory_colours) {
    // My Colors: saved with the mechanic, at most 12, clamped
    gh::Mechanic m;
    m.name = "Mix";
    CHECK(!gh::mixer_open(m));
    m.skill = 2;
    CHECK(gh::mixer_open(m));
    for (int k = 0; k < 3; ++k) m.my_colors.push_back({0.1f * float(k), 0.5f, 1.0f});
    auto back = gh::Mechanic::from_json(nlohmann::json::parse(m.to_json().dump()));
    CHECK(back && back->my_colors.size() == 3 && back->my_colors[2][0] == 0.2f && back->my_colors[2][2] == 1.0f);
    nlohmann::json j = m.to_json();
    j["my_colors"] = nlohmann::json::array();
    for (int k = 0; k < 20; ++k) j["my_colors"].push_back({2.0, -1.0, 0.5});
    j["my_colors"].push_back("junk");
    auto odd = gh::Mechanic::from_json(j);
    CHECK(odd && odd->my_colors.size() == 12 && odd->my_colors[0][0] == 1.0f && odd->my_colors[0][1] == 0.0f);
    CHECK(gh::paint_name(gh::kMyColorBase) == "My Color 1" && gh::paint_name(gh::kMyColorBase + 11) == "My Color 12");
    CHECK(gh::paint_name(gh::kMyColorBase + 12).empty());
    CHECK(gh::kChartColors + gh::extra_paints().size() < gh::kMyColorBase);  // the extras never run into My Colors
    // Badge colors: twenty, each opened by its badge only
    int badge_colours = 0;
    gh::Mechanic fresh;
    for (size_t k = 0; k < gh::extra_paints().size(); ++k) {
        const std::string src = gh::extra_paints()[k].source;
        if (src.empty()) continue;
        if (src.rfind("holiday:", 0) == 0 || src == "diag:hard") {  // holiday and diagnose colors: kept in Mechanic::paints once earned
            CHECK(!gh::extra_paint_open(fresh, k));
            gh::Mechanic got;
            got.paints = {gh::extra_paints()[k].key};
            CHECK(gh::extra_paint_open(got, k));
            continue;
        }
        if (src == "trade" || src == "owner" || src == "secret") {  // trade-only and Owner reward colors: kept in Mechanic::paints once given
            CHECK(!gh::extra_paint_open(fresh, k));
            gh::Mechanic got;
            got.paints = {gh::extra_paints()[k].key};
            CHECK(gh::extra_paint_open(got, k));
            continue;
        }
        ++badge_colours;
        CHECK(!gh::extra_paint_open(fresh, k));
        gh::Mechanic earned;
        earned.dates["badge:" + src.substr(6)] = "2026-12-13";
        CHECK(gh::extra_paint_open(earned, k));
    }
    CHECK(badge_colours == 20);
    gh::Mechanic story;
    story.paints = {"barn_red"};
    CHECK(gh::extra_paint_open(story, size_t(gh::extra_paint_index("barn_red") - int(gh::kChartColors))));
    gh::Mechanic sand;
    sand.sandbox = true;
    CHECK(gh::extra_paint_open(sand, 0) && !gh::extra_paint_open(sand, size_t(gh::extra_paint_index("krampus_black") - int(gh::kChartColors))));
    // Factory colors: every official vehicle has some, all on the chart; the car.json list wins
    for (const char* f : {"Mustang", "bronco", "F350", "f150", "torino", "tbird", "fairmont", "escort", "ecoline", "cammod", "cab", "dbuggy",
                          "Indycar", "santa"}) {
        const auto fc = gh::default_factory_colors(f);
        CHECK(fc.size() >= 2);
        for (int i : fc) CHECK(i >= 0 && i < int(gh::kChartColors));
    }
    CHECK(gh::default_factory_colors("not_a_car").empty());
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::CarDef def; std::string err;
    CHECK(gh::load_cardef(p, "Mustang", def, err));
    CHECK(def.factory_colors == gh::default_factory_colors("Mustang"));
}

#include "buyers.h"
#include "career.h"
#include "jobgen.h"
#include "painttaste.h"

TEST(paint_buyers_with_taste_and_paint_wishes) {
    gh::OwnedCar c;
    c.paint = 6;
    const std::vector<int> factory = {6, 2};
    auto has = [&](gh::PaintTaste t) { const auto v = gh::paint_tastes(c, factory); return std::find(v.begin(), v.end(), t) != v.end(); };
    CHECK(has(gh::PaintTaste::collector) && gh::paint_tastes(c, factory).size() == 1);
    c.style = "Flames";
    CHECK(has(gh::PaintTaste::hot_rodder) && !has(gh::PaintTaste::collector));
    c.style.clear(); c.finish = 5;
    CHECK(has(gh::PaintTaste::kid));
    c.finish = 0; c.look.glow = 3;
    CHECK(has(gh::PaintTaste::lowrider));
    c.look = {}; c.style = "Desert Camo";
    CHECK(has(gh::PaintTaste::off_roader));
    CHECK(gh::roll_paint_taste(c, factory, 0.7f) == gh::PaintTaste::none && gh::roll_paint_taste(c, factory, 0.1f) == gh::PaintTaste::off_roader);
    gh::OwnedCar plain;
    plain.paint = 20;
    CHECK(gh::paint_tastes(plain, factory).empty() && gh::roll_paint_taste(plain, factory, 0.0f) == gh::PaintTaste::none);
    for (int t = 1; t <= 5; ++t) {
        CHECK(gh::paint_taste_factor(gh::PaintTaste(t)) > 1.0f && gh::paint_taste_factor(gh::PaintTaste(t)) <= 1.15f);
        gh::BuyerOffer o;  // a straight offer with a taste line still fits the card
        o.taste = t;
        o.amount = 12345;
        for (int k = 0; k < 4; ++k)
            for (int w = 0; w < 3; ++w) {
                o.kind = gh::BuyerKind(k); o.words = w;
                const std::string s = gh::buyer_text(o, "1970 Plymouth Road Runner", "");
                CHECK(s.find(gh::paint_taste_line(gh::PaintTaste(t))) == 0 && s.size() + 14 <= 175);
            }
        CHECK(gh::BuyerOffer::from_json(o.to_json()).taste == t);
    }
    // the style is saved with the car
    gh::Mechanic m;
    gh::OwnedCar sc;
    sc.style = "Racing Stripes";
    m.cars.push_back(sc);
    m.job_finish = 7; m.job_style = 3;
    auto back = gh::Mechanic::from_json(nlohmann::json::parse(m.to_json().dump()));
    CHECK(back && back->cars[0].style == "Racing Stripes" && back->job_finish == 7 && back->job_style == 3);
    // paint wishes: color, finish and style must all match; they survive the save
    gh::Job j;
    gh::Job::Extra e;
    e.kind = gh::Job::Extra::paint;
    e.a = 6; e.b = 7; e.style = int(gh::PaintTex::Style::flames); e.pay = 250;
    j.extras.push_back(e);
    const auto back_job = gh::job_from_json(gh::job_to_json(j));
    CHECK(back_job && back_job->extras.size() == 1 && back_job->extras[0].style == e.style && back_job->extras[0].b == 7);
    gh::CarDef def;
    const std::string label = gh::extra_text(e, def, {});
    CHECK(label.find("Satin") != std::string::npos && label.find("Flames") != std::string::npos);
}

TEST(paint_collection_list) {
    gh::Mechanic m;
    const auto list = gh::paint_collection(m);
    int finishes = 0, colors = 0, extras = 0, open = 0;
    for (const auto& u : list) {
        finishes += u.group == "Finishes"; colors += u.group == "Colors"; extras += u.group == "Extras";
        open += u.open;
        CHECK(!u.name.empty() && !u.hint.empty());
        CHECK(u.name.find("Krampus") == std::string::npos);  // the secret stays off the list
    }
    CHECK(finishes == gh::kFinishCount - 1 && colors >= 30 && extras == 4);
    CHECK(open >= 3);  // metallic, matte, metalflake and satin are open from the start
    gh::Mechanic sand;
    sand.sandbox = true;
    int sand_open = 0;
    for (const auto& u : gh::paint_collection(sand)) sand_open += u.open;
    CHECK(sand_open > open + 20);
}

#include "paintlayers.h"

TEST(paint_layers_undo_peel_recolour) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Model m; std::string err;
    CHECK(gh::load_model(p, "cars/bronco/bronco.gltf", m, err));
    gh::PaintReplay r;
    r.model = &m;
    gh::PaintTex t;
    t.fill({0.2f, 0.2f, 0.8f});
    gh::PaintLayers L;
    CHECK(!L.active());
    L.rebase(t.img);
    const gh::Image start = t.img;
    // three steps, painted as they happen
    gh::PaintStep band;
    band.kind = gh::PaintStep::Kind::band; band.c1 = {1, 0, 0}; band.a = 0.62f; band.b = 1.01f;
    gh::PaintLayers::apply(t, band, r); L.push(band, r);
    const gh::Image after_band = t.img;
    gh::PaintStep spray;
    spray.kind = gh::PaintStep::Kind::spray; spray.c1 = {0, 1, 0}; spray.dabs = {{0.3f, 0.3f, 6}, {0.32f, 0.3f, 6}};
    gh::PaintLayers::apply(t, spray, r); L.push(spray, r);
    gh::PaintStep style;
    style.kind = gh::PaintStep::Kind::style; style.i = int(gh::PaintTex::Style::stripes); style.c1 = {0.2f, 0.2f, 0.8f}; style.c2 = {1, 1, 1};
    gh::PaintLayers::apply(t, style, r); L.push(style, r);
    const gh::Image all = t.img;
    // replay gives the same picture
    gh::PaintTex again;
    L.replay(again, r);
    CHECK(again.img.rgba == all.rgba);
    // save and load keep it all
    const auto dir = std::filesystem::temp_directory_path() / "gh_paint_layers";
    std::filesystem::create_directories(dir);
    const std::string png = (dir / "car.png").string();
    CHECK(L.save(png));
    gh::PaintLayers back;
    CHECK(back.load(png, t.img.width) && back.steps.size() == 3 && back.steps[2].kind == gh::PaintStep::Kind::style);
    gh::PaintTex t2;
    back.replay(t2, r);
    CHECK(t2.img.rgba == all.rgba);
    CHECK(!back.load(png, t.img.width * 2));  // another paint size: no layers (the picture becomes the base)
    // peel the spray from the middle: the band and stripes stay
    CHECK(L.remove(1, t, r) && L.steps.size() == 2);
    gh::PaintTex ref;
    ref.img = after_band;
    gh::PaintLayers::apply(ref, style, r);
    CHECK(t.img.rgba == ref.img.rgba);
    // recolour the band
    CHECK(L.recolor(0, {1, 1, 0}, t, r));
    int yellow = 0;
    for (size_t i = 0; i < t.img.rgba.size(); i += 4) yellow += t.img.rgba[i] == 255 && t.img.rgba[i + 1] == 255 && t.img.rgba[i + 2] == 0;
    CHECK(yellow > 300);
    // undo everything: back to the start
    CHECK(L.undo(t, r) && L.undo(t, r) && !L.undo(t, r));
    CHECK(t.img.rgba == start.rgba);
    // past the limit the oldest step is pressed into the base, and the picture is the same
    gh::PaintTex big;
    big.fill({0.5f, 0.5f, 0.5f});
    gh::PaintLayers B;
    B.rebase(big.img);
    for (size_t k = 0; k < gh::PaintLayers::kMaxSteps + 5; ++k) {
        gh::PaintStep s;
        s.kind = gh::PaintStep::Kind::spray;
        s.c1 = {float(k % 7) / 7.0f, 0.5f, 1.0f - float(k % 5) / 5.0f};
        s.dabs = {{0.05f + 0.02f * float(k), 0.5f, 4}};
        gh::PaintLayers::apply(big, s, r);
        B.push(s, r);
    }
    CHECK(B.steps.size() == gh::PaintLayers::kMaxSteps);
    gh::PaintTex rb;
    B.replay(rb, r);
    CHECK(rb.img.rgba == big.img.rgba);
    // masking tape is part of a step
    gh::PaintStep tf;
    tf.kind = gh::PaintStep::Kind::fill; tf.c1 = {0, 0, 0};
    for (const auto& dp : m.parts) if (dp.paint) { tf.taped = {dp.node}; break; }
    const gh::PaintStep tb = gh::PaintStep::from_json(tf.to_json());
    CHECK(tb.taped == tf.taped && tb.kind == gh::PaintStep::Kind::fill && !tb.label().empty());
    std::filesystem::remove_all(dir);
}

TEST(paint_finish_per_panel) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Model m; std::string err;
    CHECK(gh::load_model(p, "cars/bronco/bronco.gltf", m, err));
    // two painted panels with different nodes, and a spot in the middle of a triangle of each
    const gh::DrawPart* a = nullptr; const gh::DrawPart* b = nullptr;
    for (const auto& dp : m.parts)
        if (dp.paint && dp.count >= 3) { if (!a) a = &dp; else if (dp.node != a->node && !b) b = &dp; }
    CHECK(a && b);
    if (!a || !b) return;
    auto mid = [&](const gh::DrawPart& dp, float& u, float& v) {
        u = v = 0;
        for (int k = 0; k < 3; ++k) { u += m.vertices[dp.first + uint32_t(k)].uv[0] / 3; v += m.vertices[dp.first + uint32_t(k)].uv[1] / 3; }
    };
    float au, av, bu, bv;
    mid(*a, au, av); mid(*b, bu, bv);
    gh::FinishMap f;
    CHECK(f.empty() && f.at(au, av) == -1);
    f.fill_part(m, *a, 8);  // a chrome panel
    CHECK(f.at(au, av) == 8 && f.at(bu, bv) == -1 && !f.empty());
    f.spray(0.5f, 0.5f, 6, 5);  // a candy spot
    CHECK(f.at(0.5f, 0.5f) == 5);
    f.spray(0.5f, 0.5f, 6, -1);  // back to the car's own
    CHECK(f.at(0.5f, 0.5f) == -1 && f.at(au, av) == 8);
    // saved beside the paint, and gone when empty
    const auto dir = std::filesystem::temp_directory_path() / "gh_paint_finish";
    std::filesystem::create_directories(dir);
    const std::string png = (dir / "car.png.finish.png").string();
    CHECK(f.save(png) && std::filesystem::exists(png));
    gh::FinishMap g;
    CHECK(g.load(png) && g.img.rgba == f.img.rgba);
    gh::FinishMap none;
    CHECK(none.save(png) && !std::filesystem::exists(png));
    CHECK(!g.load(png) && g.img.rgba.empty());
    // in the layers: a chrome part step plays back, undoes, and a respray clears it; tape keeps a panel's finish
    gh::FinishMap live;
    gh::PaintReplay r;
    r.model = &m;
    r.fin = &live;
    gh::PaintTex t;
    t.fill({0.2f, 0.2f, 0.8f});
    gh::PaintLayers L;
    L.rebase(t.img, live.img);
    gh::PaintStep chrome;
    chrome.kind = gh::PaintStep::Kind::parts; chrome.c1 = {0.8f, 0.8f, 0.8f}; chrome.nodes = {a->node}; chrome.finish = 8;
    gh::PaintLayers::apply(t, chrome, r); L.push(chrome, r);
    CHECK(live.at(au, av) == 8);
    const gh::PaintStep back = gh::PaintStep::from_json(chrome.to_json());
    CHECK(back.finish == 8);
    CHECK(gh::PaintStep::from_json(gh::PaintStep{}.to_json()).finish == -2);  // plain steps lay no finish
    gh::PaintStep plain;
    plain.kind = gh::PaintStep::Kind::parts; plain.c1 = {1, 0, 0}; plain.nodes = {a->node};
    gh::PaintLayers::apply(t, plain, r); L.push(plain, r);
    CHECK(live.at(au, av) == 8);  // color only: the chrome stays
    gh::PaintTex again;
    gh::FinishMap live2;
    gh::PaintReplay r2 = r;
    r2.fin = &live2;
    L.replay(again, r2);
    CHECK(live2.at(au, av) == 8 && again.img.rgba == t.img.rgba);
    CHECK(L.undo(t, r) && L.undo(t, r) && live.empty());
    gh::PaintStep taped = chrome;
    taped.nodes = {a->node, b->node};
    gh::PaintLayers::apply(t, taped, r); L.push(taped, r);
    gh::PaintStep respray;
    respray.kind = gh::PaintStep::Kind::fill; respray.c1 = {0, 0, 0}; respray.taped = {b->node};
    gh::PaintLayers::apply(t, respray, r); L.push(respray, r);
    CHECK(live.at(au, av) == -1 && live.at(bu, bv) == 8);
    // pressed into the base past the step limit, the finish goes with it
    for (size_t k = 0; k < gh::PaintLayers::kMaxSteps; ++k) {
        gh::PaintStep s;
        s.kind = gh::PaintStep::Kind::spray; s.c1 = {0, 1, 0}; s.dabs = {{0.9f, 0.9f, 2}};
        gh::PaintLayers::apply(t, s, r); L.push(s, r);
    }
    gh::FinishMap live3;
    r2.fin = &live3;
    L.replay(again, r2);
    CHECK(live3.at(bu, bv) == 8 && live3.at(au, av) == -1);
    std::filesystem::remove_all(dir);
}

TEST(paint_mud_on_offroad_arrivals) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Model m; std::string err;
    CHECK(gh::load_model(p, "cars/bronco/bronco.gltf", m, err));
    const gh::Rgb green{74 / 256.0f, 84 / 256.0f, 34 / 256.0f};
    gh::PaintTex plain, muddy;
    plain.fill(green);
    muddy.fill(green);
    muddy.mud(m, 0.6f, 3);
    auto differs = [&](const gh::PaintTex& t) {
        int n = 0;
        for (size_t i = 0; i < t.img.rgba.size(); i += 4)
            n += std::abs(int(t.img.rgba[i]) - int(plain.img.rgba[i])) + std::abs(int(t.img.rgba[i + 1]) - int(plain.img.rgba[i + 1])) > 12;
        return n;
    };
    const int total = int(plain.img.rgba.size() / 4);
    CHECK(differs(muddy) > total / 50 && differs(muddy) < total * 3 / 4); // mud low down, clean paint up top
    gh::PaintTex none = plain;
    none.mud(m, 0, 3);
    CHECK(none.img.rgba == plain.img.rgba);  // no mud = untouched
}


TEST(interior_color_dyes_carpet_seats_and_doors) {
    // L3: an interior color dyes the stock carpet, door panels, headliner and seats; upgrades keep their own look
    gh::CarDef def;
    auto part = [&](int id, const char* name, const char* mesh) {
        gh::PartDef d; d.id = id; d.name = name; d.mesh = mesh; d.region = gh::Region::body;
        def.parts.push_back(d); def.interior.push_back(mesh);
    };
    part(2103, "Carpet", "$int_carpet");
    part(2112, "Plush Carpet", "$int_plush");
    part(2105, "Door Panels", "$int_doors");
    part(2104, "Headliner", "$int_headliner");
    part(1, "Front Seats", "$fseats");
    part(2116, "Tuck & Roll Seat Covers", "$int_tuck_roll");
    part(2106, "Floor Mats", "$int_mats");
    CHECK(gh::interior_dyed("$int_carpet", &def) && gh::interior_dyed("$int_doors", &def));
    CHECK(gh::interior_dyed("$int_headliner", &def) && gh::interior_dyed("$fseats", &def));
    CHECK(!gh::interior_dyed("$int_plush", &def) && !gh::interior_dyed("$int_tuck_roll", &def) && !gh::interior_dyed("$int_mats", &def));
    CHECK(!gh::interior_dyed("$hood", &def) && !gh::interior_dyed("$int_carpet", nullptr));
    gh::Model m;
    for (const char* n : {"$int_carpet", "$int_plush", "$fseats", "$hood"}) { gh::DrawPart dp; dp.node = n; m.parts.push_back(dp); }
    m.parts[0].texture = 0;   // the carpet's picture: kept, tinted
    const std::vector<gh::Rgb> chart = {{0.05f, 0.05f, 0.05f}, {0.6f, 0.1f, 0.1f}, {0.8f, 0.75f, 0.6f}};
    CHECK(gh::build_part_looks(m, &def, {}, {1, 1, 1}, chart).empty());   // stock, no factory color: nothing
    gh::CarLook l; l.inside = 1;
    CHECK(l.any());
    auto looks = gh::build_part_looks(m, &def, l, {1, 1, 1}, chart);
    CHECK(looks.size() == 4 && looks[0].mode == 1 && looks[0].color[0] > looks[0].color[1]);
    CHECK(looks[1].mode == 0 && looks[2].mode == 2 && looks[3].mode == 0);
    def.interior_color = 2;   // the factory color shows while the look is stock
    looks = gh::build_part_looks(m, &def, {}, {1, 1, 1}, chart);
    CHECK(looks.size() == 4 && looks[2].mode == 2 && looks[2].color[2] > 0.3f);
    // saved with the car
    gh::Mechanic mech;
    gh::OwnedCar c; c.car_id = 7; c.in_workshop = true; c.look.inside = 13;
    mech.cars.push_back(c);
    const auto back = gh::Mechanic::from_json(mech.to_json());
    CHECK(back && !back->cars.empty() && back->cars[0].look.inside == 13);
    // a customer's interior color wish is met by the car in the workshop
    gh::Job job; gh::Job::Extra e; e.kind = gh::Job::Extra::inside; e.a = 13; job.extras.push_back(e);
    gh::Auto car(def);
    CHECK(gh::extra_done(e, job, car, mech));
    mech.cars[0].look.inside = 0;
    CHECK(!gh::extra_done(e, job, car, mech));
}

TEST(interior_worn_parts_look_faded) {
    // G1: inside parts in poor condition come out faded and grimy; good ones and outside parts stay as they are
    gh::CarDef def;
    gh::PartDef d; d.id = 2103; d.name = "Carpet"; d.mesh = "$int_carpet"; d.region = gh::Region::body;
    def.parts.push_back(d); def.interior.push_back(d.mesh);
    gh::Model m;
    for (const char* n : {"$int_carpet", "$hood"}) { gh::DrawPart dp; dp.node = n; dp.color[0] = dp.color[1] = dp.color[2] = 0.5f; m.parts.push_back(dp); }
    m.parts[0].texture = 0;
    const std::vector<gh::Rgb> chart = {{0.6f, 0.1f, 0.1f}};
    std::map<std::string, int> worn = {{"$int_carpet", 3}, {"$hood", 0}};
    CHECK(gh::build_part_looks(m, &def, {}, {1, 1, 1}, chart, &worn).empty());   // fine inside, the hood isn't inside
    worn["$int_carpet"] = 0;
    auto looks = gh::build_part_looks(m, &def, {}, {1, 1, 1}, chart, &worn);
    CHECK(looks.size() == 2 && looks[0].mode == 1 && looks[0].color[0] < 0.7f && looks[0].color[2] < looks[0].color[0]);
    CHECK(looks[1].mode == 0);
    gh::CarLook l; l.inside = 0;   // dyed and worn: the dye fades too
    const auto dyed = gh::build_part_looks(m, &def, l, {1, 1, 1}, chart, nullptr);
    looks = gh::build_part_looks(m, &def, l, {1, 1, 1}, chart, &worn);
    CHECK(looks[0].color[0] < dyed[0].color[0]);
    CHECK(gh::interior_wear(1)[0] > gh::interior_wear(0)[0] && gh::interior_wear(2)[0] == 1.0f);
}

TEST(interior_dash_lights_glow_at_night) {
    // L5: gauges and stereos inside glow after dark; the dash and outside parts don't
    gh::CarDef def;
    auto part = [&](int id, const char* name, const char* mesh, bool inside) {
        gh::PartDef d; d.id = id; d.name = name; d.mesh = mesh; d.region = gh::Region::body;
        def.parts.push_back(d); if (inside) def.interior.push_back(mesh);
    };
    part(2100, "Dash", "$int_dash", true);
    part(2101, "Gauges", "$int_gauges", true);
    part(2111, "Custom Stereo", "$int_custom_stereo", true);
    part(5, "Fog Gauges", "$fog", false);
    gh::Model m;
    for (const char* n : {"$int_dash", "$int_gauges", "$int_custom_stereo", "$fog"}) { gh::DrawPart dp; dp.node = n; m.parts.push_back(dp); }
    CHECK(gh::light_dash(m, def) == 2);
    CHECK(!m.parts[0].glow && m.parts[1].glow && m.parts[2].glow && !m.parts[3].glow);
    def.interior.clear();
    gh::Model m2 = m; for (auto& p : m2.parts) p.glow = false;
    CHECK(gh::light_dash(m2, def) == 0);
}
