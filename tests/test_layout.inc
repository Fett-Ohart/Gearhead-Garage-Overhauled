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
    CHECK(o.skin().empty() && !o.bin_tall() && o.wide());  // Classic: the original art, but wide screens stay (Fett, Dec 16)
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

// A UI style with its own layout: things move (and size) with their rectangle, clicks map back, and where
// a moved thing used to be there is nothing; its 16:9 design is squeezed for 16:10; pop-ups are not moved.
TEST(layout_skin_moves) {
    gh::Layout l;
    gh::SkinScreen s;
    s.moves = {{{5, 85, 380, 257}, {100, 60, 400, 300}}, {{522, 103, 118, 30}, {10, 400, 118, 30}}};
    s.wide = {{{5, 85, 380, 257}, {5, 60, 600, 300}}};
    l.use(gh::wide_plan("workshop"));
    l.use_skin(&s);
    CHECK(l.skinned() && !l.skin_wide());
    SDL_FRect v = l.map_rect({5, 85, 380, 257});
    CHECK(std::fabs(v.x - 100) < 0.01f && std::fabs(v.y - 60) < 0.01f && std::fabs(v.w - 400) < 0.01f && std::fabs(v.h - 300) < 0.01f);
    SDL_FRect b = l.map_rect({522, 103, 118, 30});
    CHECK(b.x == 10 && b.y == 400 && b.w == 118);
    SDL_FRect same = l.map_rect({401, 97, 89, 64});  // not moved
    CHECK(same.x == 401 && same.y == 97);
    SDL_FPoint c = l.to_classic({300, 210});  // the view's middle comes back as the classic view's middle
    CHECK(std::fabs(c.x - 195) < 0.01f && std::fabs(c.y - 213.5f) < 0.01f);
    CHECK(l.to_classic({600, 110}).x < -1000);  // where Show Condition was
    SDL_FPoint t = l.to_classic({20, 410});
    CHECK(std::fabs(t.x - 532) < 0.01f && std::fabs(t.y - 113) < 0.01f);
    SDL_FPoint p = l.map_pt(530, 110);
    CHECK(p.x == 18 && p.y == 407);
    l.push(50);  // a pop-up box: only pushed, never moved
    CHECK(l.map_rect({522, 103, 118, 30}).x == 572);
    l.pop();
    l.set_extra(gh::Layout::kFull);  // 16:9: the style's wide design, 1:1
    CHECK(l.skin_wide());
    v = l.map_rect({5, 85, 380, 257});
    CHECK(std::fabs(v.w - 600) < 0.01f && std::fabs(v.y - 60) < 0.01f);
    CHECK(l.to_classic({620, 110}).x > 520);  // not moved in the wide design: Show Condition is where it was
    l.set_extra(128);  // 16:10: the 854 design squeezed to 768
    v = l.map_rect({5, 85, 380, 257});
    CHECK(std::fabs(v.w - 600.0f * 768 / 854) < 0.01f);
    c = l.to_classic({v.x + v.w / 2, v.y + v.h / 2});
    CHECK(std::fabs(c.x - 195) < 0.05f && std::fabs(c.y - 213.5f) < 0.05f);
    gh::SkinScreen narrow_only;
    narrow_only.moves = s.moves;
    l.use_skin(&narrow_only);  // no wide design: the 640 layout sits in the middle
    CHECK(l.skinned() && !l.skin_wide());
    v = l.map_rect({5, 85, 380, 257});
    CHECK(std::fabs(v.x - 164) < 0.01f);
    l.use_skin(nullptr);
    CHECK(!l.skinned());
}

#include "styleunlock.h"
#include "mechanic.h"

// Style unlocks: goals read what the save already proves; one mechanic opens a style for everyone.
TEST(layout_style_unlocks) {
    gh::Mechanic a, b;
    CHECK(gh::style_goal_met("", a) && !gh::style_goal_met("jobs25", a) && !gh::style_goal_met("nope", a));
    a.random_done = 25;
    CHECK(gh::style_goal_met("jobs25", a));
    b.stats["parts_scrapped"] = 150;
    b.titles.push_back("Rival Beaten");
    CHECK(gh::style_goal_met("scrap150", b) && gh::style_goal_met("rival", b) && !gh::style_goal_met("rival", a));
    std::vector<std::pair<std::string, std::string>> st{{"steel", ""}, {"peg", "jobs25"}, {"comic", "scrap150"}, {"toy", "santa"}};
    auto locked = gh::locked_styles(st, {&a});
    CHECK(locked.count("comic") && locked.count("toy") && !locked.count("peg") && !locked.count("steel"));
    locked = gh::locked_styles(st, {&a, &b});
    CHECK(!locked.count("comic") && locked.count("toy"));
    b.sandbox = true;  // the Legend's free-build garage proves nothing
    CHECK(gh::locked_styles(st, {&b}).count("comic"));
    for (const char* g : {"jobs25", "rival", "pickett", "trackday", "santa", "scrap150", "fit1000", "badges30", "chapters", "secrets3", "owner"})
        CHECK(!gh::style_goal_text(g).empty());
    auto s = gh::Settings::parse("style_unlocks = true\n");
    CHECK(s.style_unlocks && !gh::Settings::parse("").style_unlocks);
}

// Style Options settings: accents per style, the click sound and the pointer survive a save.
TEST(layout_style_options_settings) {
    std::vector<std::string> probs;
    auto s = gh::Settings::parse("style_accent = steel:blue,comic:gold\nstyle_click = true\nui_pointer = spark\n", &probs);
    CHECK(probs.empty() && s.accent_for("steel") == "blue" && s.accent_for("comic") == "gold" && s.accent_for("toy").empty());
    CHECK(s.style_click && s.ui_pointer == "spark");
    s.set_accent("comic", "");
    auto t = gh::Settings::parse(s.to_text(), &probs);
    CHECK(t.accent_for("steel") == "blue" && t.accent_for("comic").empty() && t.style_click && t.ui_pointer == "spark");
    auto bad = gh::Settings::parse("ui_pointer = laser\nstyle_accent = ../x\n", &probs);
    CHECK(bad.ui_pointer == "style" && bad.style_accents.empty() && !probs.empty());
}
