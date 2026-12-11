#include "font.h"
#include "workshop.h"

TEST(font_standard_glyphs) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::BitmapFont f;
    CHECK(f.load(p, "gfx/Gfx24/fonts/standard.png", gh::BitmapFont::kAllChars));
    CHECK(f.ok() && f.height() > 5);
    CHECK(f.width("A") > 0);
    CHECK(f.width("AB") > f.width("A"));
    CHECK(f.width("") == 0);
    std::string cut = f.fit("Front Windshield Front Windshield Front Windshield", 60);
    CHECK(cut.size() > 3 && cut.substr(cut.size() - 3) == "...");
    CHECK(f.width(cut) <= 60);
}

TEST(workshop_take_off_and_put_back) {
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::Auto a(d);
    a.fill_stock();
    gh::Workshop w;
    int hood = -1;
    for (const auto& p : d.parts) if (p.name == "Hood") hood = p.id;
    CHECK(a.is_fitted(hood));
    // Complete tab only looks.
    CHECK(!w.click_part(a, hood));
    CHECK(a.is_fitted(hood) && w.status == "Hood");
    // Wrong tab only looks too.
    w.tab = int(gh::Region::engine);
    CHECK(!w.click_part(a, hood));
    w.tab = int(d.part(hood)->region);
    // Something sitting on top blocks it; otherwise it comes off.
    gh::FitCheck c = a.can_remove(hood);
    if (!c) {
        CHECK(!w.click_part(a, hood));
        CHECK(w.status.rfind("Remove first: ", 0) == 0);
        for (int id : c.parts) if (a.is_fitted(id)) a.remove(id);
    }
    int cond = a.find(hood)->condition;
    CHECK(w.click_part(a, hood));
    CHECK(!a.is_fitted(hood) && w.bin.size() == 1 && w.status == "Removed Hood");
    CHECK(w.bin_label(a, 0) == "Hood" && w.bin_label(a, 1).empty());
    CHECK(w.click_bin(a, 0));
    CHECK(a.is_fitted(hood) && a.find(hood)->condition == cond && w.bin.empty());
    CHECK(!w.click_bin(a, 0));
}

TEST(workshop_engine_strip_and_rebuild) {
    // Take every engine part off in an allowed order, then put them all back from the bin.
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::Auto a(d);
    a.fill_stock();
    gh::Workshop w;
    w.tab = int(gh::Region::engine);
    size_t engine = 0;
    for (const auto& f : a.fitted()) if (d.part(f.id)->region == gh::Region::engine) ++engine;
    CHECK(engine > 5);
    for (int pass = 0; pass < 50; ++pass) {
        bool any = false;
        std::vector<int> ids;
        for (const auto& f : a.fitted()) if (d.part(f.id)->region == gh::Region::engine) ids.push_back(f.id);
        for (int id : ids) if (w.click_part(a, id)) any = true;
        if (!any) break;
    }
    size_t left = 0;
    for (const auto& f : a.fitted()) if (d.part(f.id)->region == gh::Region::engine) ++left;
    CHECK(left == 0);
    CHECK(w.bin.size() == engine);
    for (int pass = 0; pass < 50 && !w.bin.empty(); ++pass)
        for (int r = int(w.bin.size()) - 1; r >= 0; --r) { w.bin_scroll = 0; w.click_bin(a, r); }
    CHECK(w.bin.empty());
    // Scrolling stays inside the bin.
    w.scroll(5);
    CHECK(w.bin_scroll == 0);
}
