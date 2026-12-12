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
    gh::bind_key(s, "catalog", SDLK_K);
    CHECK(gh::bound_key(s, "catalog") == SDLK_K && gh::key_action(s, SDLK_B).empty());
    gh::bind_key(s, "catalog", SDLK_L);  // L was the Car Lot's: it takes the catalog's old key K
    CHECK(gh::bound_key(s, "catalog") == SDLK_L && gh::bound_key(s, "carlot") == SDLK_K);
    gh::bind_key(s, "catalog", SDLK_ESCAPE);  // refused
    CHECK(gh::bound_key(s, "catalog") == SDLK_L);
    gh::bind_key(s, "nope", SDLK_Q);  // unknown action: nothing
    CHECK(gh::key_action(s, SDLK_Q).empty());
    auto back = gh::Settings::parse(s.to_text());
    CHECK(back.keys == s.keys && gh::bound_key(back, "carlot") == SDLK_K);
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
    CHECK(m.key(SDLK_ESCAPE, s) == "back" && m.page() == gh::GameMenu::Page::settings);
}
