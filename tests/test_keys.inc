#include "bay.h"
#include "dialog.h"
#include "workshop.h"
#include "gamemenu.h"
#include "keys.h"

TEST(shortcut_keys_bind_swap_and_save) {
    gh::Settings s;
    CHECK(gh::bound_key(s, "catalog") == SDLK_B && gh::key_action(s, SDLK_B) == "catalog");
    CHECK(gh::key_action(s, SDLK_Z).empty());
    // every default is distinct and bindable
    for (const auto& a : gh::key_actions()) {
        CHECK(gh::bindable(a.def));
        CHECK(gh::key_action(s, a.def) == a.id);
    }
    gh::bind_key(s, "catalog", SDLK_U);
    CHECK(gh::bound_key(s, "catalog") == SDLK_U && gh::key_action(s, SDLK_B).empty());
    gh::bind_key(s, "catalog", SDLK_L);  // L was the Car Lot's: it takes the catalog's old key U
    CHECK(gh::bound_key(s, "catalog") == SDLK_L && gh::bound_key(s, "carlot") == SDLK_U);
    gh::bind_key(s, "catalog", SDLK_ESCAPE);  // refused
    CHECK(gh::bound_key(s, "catalog") == SDLK_L);
    gh::bind_key(s, "nope", SDLK_Q);  // unknown action: nothing
    CHECK(gh::key_action(s, SDLK_Q).empty());
    auto back = gh::Settings::parse(s.to_text());
    CHECK(back.keys == s.keys && gh::bound_key(back, "carlot") == SDLK_U);
    gh::bind_key(s, "catalog", SDLK_B);  // back to its default: no longer stored
    CHECK(!s.keys.count("catalog"));
    gh::reset_keys(s);
    CHECK(s.keys.empty() && gh::bound_key(s, "carlot") == SDLK_L);
    std::vector<std::string> problems;
    auto bad = gh::Settings::parse("key.catalog = NotAKey\nkey.photo = Space\n", &problems);
    CHECK(problems.size() == 1 && !bad.keys.count("catalog") && gh::bound_key(bad, "photo") == SDLK_SPACE);
    CHECK(gh::key_name(SDLK_F5) == "F5" && gh::key_name(SDLK_UNKNOWN) == "None");
}

TEST(keys_page_binds_the_next_key) {
    gh::GameMenu m;
    gh::Settings s;
    m.open_settings(gh::GameMenu::Look::game);
    for (const auto& sp : m.spots())  // Keys is on the Keys tab
        if (sp.id == "tab:3") { m.mouse_down(sp.rect.x + 2, sp.rect.y + 2); m.mouse_up(sp.rect.x + 2, sp.rect.y + 2, s); }
    std::string id;
    for (const auto& sp : m.spots()) if (sp.id == "keys+") id = sp.id;
    CHECK(!id.empty());
    auto spots = m.spots();
    for (const auto& sp : spots)
        if (sp.id == "keys+") { m.mouse_down(sp.rect.x + 2, sp.rect.y + 2); m.mouse_up(sp.rect.x + 2, sp.rect.y + 2, s); }
    CHECK(m.page() == gh::GameMenu::Page::keys);
    CHECK(m.key(SDLK_RETURN, s) == "scroll" && m.waiting_for_key());  // first line: Complete Tab
    CHECK(m.key(SDLK_9, s) == "keys" && !m.waiting_for_key());
    CHECK(gh::bound_key(s, "tab_complete") == SDLK_9);
    CHECK(m.key(SDLK_RETURN, s) == "scroll" && m.key(SDLK_ESCAPE, s) == "scroll");  // Esc cancels
    CHECK(gh::bound_key(s, "tab_complete") == SDLK_9);
    for (const auto& sp : m.spots())  // Picture: the keyboard picture opens over the Keys page
        if (sp.id == "picture") { m.mouse_down(sp.rect.x + 2, sp.rect.y + 2); CHECK(m.mouse_up(sp.rect.x + 2, sp.rect.y + 2, s) == "keypicture"); }
    CHECK(m.page() == gh::GameMenu::Page::keys);
    CHECK(m.key(SDLK_ESCAPE, s) == "back" && m.page() == gh::GameMenu::Page::settings);
}

TEST(comfort_settings_round_trip_and_panel_rows) {
    gh::Settings s;
    CHECK(s.pause_unfocused && !s.large_text && !s.colorblind && s.no_ask.empty());
    s.pause_unfocused = false; s.large_text = true; s.colorblind = true; s.no_ask = {"buy", "scrap"};
    auto b = gh::Settings::parse(s.to_text());
    CHECK(!b.pause_unfocused && b.large_text && b.colorblind && b.no_ask == std::vector<std::string>({"buy", "scrap"}));
    auto odd = gh::Settings::parse("no_ask = buy, nonsense ,repair\n");
    CHECK(odd.no_ask == std::vector<std::string>({"buy", "repair"}));
    gh::GameMenu m;
    CHECK(m.change("away", 1, s) == "away" && s.pause_unfocused);
    CHECK(m.change("text", 1, s) == "text" && !s.large_text);
    CHECK(m.change("colors", 1, s) == "colors" && !s.colorblind);
    CHECK(m.value_text("ask", s) == "Reset" && m.change("ask", 1, s) == "ask" && s.no_ask.empty());
    CHECK(m.value_text("ask", s) == "Always" && m.change("ask", 1, s).empty());
    // every settings row fits above the OK button
    m.open_settings(gh::GameMenu::Look::game);
    auto sp = m.spots();
    float lowest = 0;
    for (const auto& x : sp) if (x.id != "ok" && x.id != "reset" && x.id != "picture") lowest = std::max(lowest, x.rect.y + x.rect.h);
    CHECK(lowest <= sp.back().rect.y && m.frame().y >= 0 && m.frame().y + m.frame().h <= 480);
}

TEST(condition_colours_colour_blind_and_dialog_tick) {
    const float* g = gh::Workshop::condition_color(3);
    CHECK(g[1] > g[2]);  // green
    gh::Workshop::colorblind = true;
    const float* b = gh::Workshop::condition_color(3);
    CHECK(b[2] > b[1] && b[2] > b[0]);  // blue
    gh::Workshop::colorblind = false;
    gh::Dialog d = gh::Dialog::confirm(gh::Dialog::Style::game, "Buy Part", "Buy it?", "buy:3");
    CHECK(!d.skip());
    d.allow_skip();
    SDL_FRect r = d.skip_rect();
    d.mouse_down(r.x + 2, r.y + 2);
    CHECK(d.mouse_up(r.x + 2, r.y + 2).empty() && d.skip() && d.open());
    d.mouse_down(r.x + 2, r.y + 2);
    d.mouse_up(r.x + 2, r.y + 2);
    CHECK(!d.skip());
    CHECK(d.buttons()[0].rect.y > r.y + r.h);  // the tick line sits above the buttons
}

TEST(workshop_bay_room_and_setting) {
    auto s = gh::Settings::parse("workshop = gray\n");
    CHECK(s.workshop == "gray" && !s.workshop_bay());
    CHECK(gh::Settings::parse(s.to_text()).workshop == "gray");
    s.workshop = "bay";
    CHECK(s.workshop_bay());
    s.original_game = true;
    CHECK(!s.workshop_bay());
    gh::GameMenu m;
    CHECK(m.value_text("bay", s) == "Bay" && m.change("bay", 1, s) == "bay" && s.workshop == "gray");
    gh::Model bay = gh::make_bay({-160, -36, -70}, {160, 60, 70}, -36);
    CHECK(!bay.parts.empty() && bay.textures.size() == 4);
    CHECK(std::fabs(bay.min.y + 36) < 0.01f && bay.max.x > 160 + 64 && bay.min.z < -70 - 64);
    for (const auto& p : bay.parts) CHECK(p.first + p.count <= bay.vertices.size() && p.node.rfind("bay:", 0) == 0);
    std::vector<std::string> hide;
    gh::bay_hidden(bay, {0, 50, 0}, hide);
    CHECK(hide.empty());  // inside the room: everything shows
    gh::bay_hidden(bay, {bay.max.x + 100, 50, 0}, hide);
    bool back = false, front = false;
    for (const auto& h : hide) { back |= h.rfind("bay:back:", 0) == 0; front |= h.rfind("bay:front:", 0) == 0; }
    CHECK(back && !front);
    // just past a wall (inside the floor apron) still leaves that wall out
    gh::bay_hidden(bay, {0, 50, -70 - 3.0f * 64 - 30}, hide);
    bool left = false;
    for (const auto& h : hide) left |= h == "bay:left:upper";
    CHECK(left);
    // the floor goes under the fitted wheels, not under taller spare wheels that are not on
    gh::Model car;
    auto tri = [&](const std::string& node, float y) {
        gh::DrawPart p; p.node = node; p.first = uint32_t(car.vertices.size()); p.count = 3;
        for (int i = 0; i < 3; ++i) { gh::Vertex v{}; v.pos[1] = y + i; car.vertices.push_back(v); }
        car.parts.push_back(p);
    };
    tri("^flwheel", -30); tri("^flmwhl", -60); tri("#block", -10);
    auto shown = [](const std::string& n) { return n != "^flmwhl"; };
    CHECK(std::fabs(gh::bay_floor(car, shown, 0) + 30) < 0.01f);
    auto none = [](const std::string& n) { return n == "#block"; };
    CHECK(std::fabs(gh::bay_floor(car, none, 0) + 30) < 0.01f);
    // every stock wheel swapped for an aftermarket one (kit parts carry open_state = draw only when fitted):
    // the floor goes under the fitted upgrade wheels, not up to the body
    tri("^Left Front Sport Wheel", -31); car.parts.back().open_state = true;
    auto sport = [](const std::string& n) { return n == "#block" || n == "^Left Front Sport Wheel"; };
    CHECK(std::fabs(gh::bay_floor(car, sport, 0) + 31) < 0.01f);
}

TEST(no_two_keys_clash_and_the_keys_sheet_lists_them) {
    gh::Settings s;
    const auto clashes = gh::key_clashes(s);
    for (const auto& c : clashes) SDL_Log("key clash: %s", c.c_str());
    CHECK(clashes.empty());
    for (const auto& a : gh::key_actions())  // no default sits on a key a screen keeps for itself
        for (const auto& f : gh::fixed_keys()) CHECK(a.def != f.key);
    gh::Settings bad;
    bad.keys["catalog"] = unsigned(SDLK_L);  // hand-edited settings.ini: the Car Lot's key twice
    bad.keys["photo"] = unsigned(SDLK_ESCAPE);
    CHECK(gh::key_clashes(bad).size() == 2);
    const auto sheet = gh::keys_sheet(s, "catalog");
    bool find = false, cat = false, sheet_key = false;
    for (const auto& [what, key] : sheet) {
        find |= key == "/";
        cat |= what == "Catalog" && key == "B";
        sheet_key |= what == "Keys Sheet (hold)" && key == "K";
    }
    CHECK(find && cat && sheet_key);
    bool find_ws = false;
    for (const auto& [what, key] : gh::keys_sheet(s, "workshop")) find_ws |= key == "/";
    CHECK(!find_ws);  // the catalog's find key only on the catalog's sheet
}
