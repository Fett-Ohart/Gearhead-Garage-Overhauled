#include <set>
#include "layout.h"
#include "wideplans.h"
#include "workshop.h"
#include "cardef.h"

TEST(layout_canvas_for_window_shapes) {
    CHECK(gh::Layout::extra_for(1280, 960, true) == 0);
    CHECK(gh::Layout::extra_for(1280, 720, true) == 214);
    CHECK(gh::Layout::extra_for(1280, 800, true) == 128);
    CHECK(gh::Layout::extra_for(1920, 1080, false) == 0);  // Wide Screen off: black bars as before
    CHECK(gh::Layout::extra_for(1024, 768, true) == 0);
}

TEST(layout_workshop_view_and_bin_grow) {
    gh::Layout l;
    l.set_extra(214);
    l.use(gh::wide_plan("workshop"));
    CHECK(l.width() == 854);
    const SDL_FRect v = l.map_rect({5, 85, 380, 257});
    CHECK(std::fabs(v.x - 5) < 0.01f && std::fabs(v.w - 594) < 0.01f);
    const SDL_FRect b = l.map_rect(gh::kWorkshopBin);
    CHECK(std::fabs(b.w - 594) < 0.01f);
    // a Parts Bin slot inside the bin stretches with it
    const SDL_FRect s = l.map_rect({7, 372, 93, 50});
    CHECK(s.w > 140 && s.w < 150);
    // points in the view map there and back
    for (float x : {5.0f, 100.0f, 299.0f, 301.0f, 384.0f}) {
        const float cx = l.map_x(x, 200);
        const SDL_FPoint back = l.to_classic({cx, 200});
        CHECK(std::fabs(back.x - x) < 0.01f);
    }
    // buttons right of the view keep their size and move over by the whole room
    const SDL_FRect btn = l.map_rect({520, 150, 110, 30});
    CHECK(std::fabs(btn.x - 734) < 0.01f && std::fabs(btn.w - 110) < 0.01f);
    CHECK(std::fabs(l.to_classic({btn.x + 5, 160}).x - 525) < 0.01f);
    // pop-up boxes move as one piece to the middle
    l.push(l.centre_dx());
    CHECK(std::fabs(l.map_x(100, 300) - 207) < 0.01f);
    l.pop();
}

TEST(layout_screens_without_a_plan_sit_in_the_middle) {
    gh::Layout l;
    l.set_extra(214);
    l.use(gh::wide_plan("catalog"));
    CHECK(l.plan() == nullptr);
    CHECK(std::fabs(l.map_x(0, 10) - 107) < 0.01f);
    CHECK(std::fabs(l.to_classic({107, 10}).x) < 0.01f);
    l.set_extra(0);
    CHECK(std::fabs(l.map_x(33, 10) - 33) < 0.01f);  // 4:3: nothing moves
}

TEST(layout_parts_bin_columns_scroll) {
    gh::Workshop w;
    for (int i = 0; i < 20; ++i) w.bin.push_back(gh::FittedPart{});
    CHECK(w.shown() == 8);
    w.scroll(1);
    CHECK(w.bin_scroll == 4);
    w.set_columns(6);
    CHECK(w.shown() == 12 && w.bin_scroll % 6 == 0);
    w.scroll(5);
    CHECK(w.bin_scroll == 12);  // 20 parts, 12 shown: the last row starts at 12
    w.set_columns(4);
    CHECK(w.bin_scroll == 12 && w.shown() == 8);
}

TEST(layout_ui_style_setting) {
    auto d = gh::Settings::parse("");
    CHECK(d.ui_style == "steel" && d.skin() == "steel");  // Steel is the Enhanced default
    std::vector<std::string> probs;
    auto s = gh::Settings::parse("ui_style = classic\nwide_screen = false\nparts_bin = tall\n", &probs);
    CHECK(probs.empty() && s.skin().empty() && !s.wide_screen && s.bin_tall());
    auto o = gh::Settings::parse("ui_style = hotrod\noriginal_game = true\n", &probs);
    CHECK(o.skin().empty() && !o.bin_tall() && !o.wide());  // Original: the original art and layout
    auto bad = gh::Settings::parse("ui_style = ../etc\n", &probs);
    CHECK(bad.ui_style == "steel" && !probs.empty());
}

// Every style in the pack has the same art as Steel, each picture at 4x the original's size.
TEST(layout_ui_styles_in_pack) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) return;
    auto idx = p.load_json("skins/index.json");
    if (!idx) return;  // a pack made without the UI styles step
    CHECK(idx->is_array() && idx->size() >= 7);
    const char* files[] = {"gfx/Gfx24/workshop.png", "gfx/Gfx24/workshopup.png", "gfx/Gfx24/workshopdn.png",
                           "gfx/Gfx24/carlot.png", "gfx/Gfx24/carlotdn.png", "gfx/Gfx24/catalogup.png",
                           "gfx/Gfx24/junkyardup.png", "gfx/Gfx24/auctiondn.png", "gfx/Gfx24/signin.png",
                           "gfx/Gfx24/overlays/dialog/frame.png", "gfx/Gfx24/overlays/dialog/okup.png"};
    std::set<std::string> ids;
    for (const auto& s : *idx) {
        std::string id = s.value("id", "");
        CHECK(!id.empty() && !s.value("name", "").empty() && ids.insert(id).second);
        for (const char* f : files) {
            auto big = p.image_size("skins/" + id + "/" + f);
            auto orig = p.image_size(f);
            CHECK(big && orig && big->first == orig->first * 4 && big->second == orig->second * 4);
        }
    }
    for (const char* id : {"steel", "hazard", "peg", "hotrod", "fifties", "chrome", "blueprint"})
        CHECK(ids.count(id));
}
