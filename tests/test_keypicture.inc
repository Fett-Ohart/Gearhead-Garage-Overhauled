#include "keypicture.h"

// The keyboard picture is built from the live key settings: every shortcut and every key a screen keeps for
// itself must show on it, on its drawn key (or, for a key the drawing has no room for, in its Other keys line).
// A new shortcut added anywhere shows up by itself; this fails if one ever goes missing.
TEST(keyboard_picture_shows_every_key) {
    gh::Settings s;
    auto shown = [&](const gh::Settings& st, bool original, const std::string& id, SDL_Keycode k) {
        for (const auto& [kk, uses] : gh::key_uses(st, original))
            if (kk == k)
                for (const auto& u : uses) if (u.id == id) return true;
        return false;
    };
    for (const auto& a : gh::key_actions()) {
        const SDL_Keycode k = gh::bound_key(s, a.id);
        CHECK(k != SDLK_UNKNOWN);
        if (!shown(s, false, a.id, k)) std::printf("  shortcut '%s' (%s) is not on the keyboard picture\n", a.id, a.label);
        CHECK(shown(s, false, a.id, k));
        // the default keys all sit on the drawn keyboard, not in the Other keys line
        if (!gh::layout_cap(k)) std::printf("  shortcut '%s' defaults to %s, a key the picture doesn't draw\n", a.id, gh::key_name(k).c_str());
        CHECK(gh::layout_cap(k) != nullptr);
        // Original mode leaves off only the Enhanced shortcuts
        CHECK(shown(s, true, a.id, k) == !gh::enhanced_only_key(a.id));
        // every shortcut works on some screen tab besides All
        bool some_tab = false;
        for (const auto& [kk, uses] : gh::key_uses(s, false))
            for (const auto& u : uses)
                if (u.id == a.id)
                    for (int t = 1; t < int(gh::keypic_tabs().size()); ++t) some_tab |= gh::use_on_tab(u, t);
        CHECK(some_tab);
    }
    for (const auto& f : gh::fixed_keys()) {
        bool found = false;
        for (const auto& [kk, uses] : gh::key_uses(s, true))
            if (kk == f.key) for (const auto& u : uses) found |= u.fixed && u.label == f.label;
        if (!found) std::printf("  fixed key '%s' is not on the keyboard picture\n", f.label);
        CHECK(found);
        CHECK(gh::layout_cap(f.key) != nullptr);
    }
    // a remapped key moves on the picture, and a key off the drawing (number pad) is still listed
    gh::bind_key(s, "condition", SDLK_U);
    CHECK(shown(s, false, "condition", SDLK_U));
    CHECK(!shown(s, false, "condition", SDLK_C));
    gh::bind_key(s, "photo", SDLK_KP_5);
    CHECK(shown(s, false, "photo", SDLK_KP_5));
    CHECK(gh::layout_cap(SDLK_KP_5) == nullptr);
    // no two drawn keys overlap
    const auto& lay = gh::keyboard_layout();
    for (size_t i = 0; i < lay.size(); ++i)
        for (size_t j = i + 1; j < lay.size(); ++j) {
            const auto &a = lay[i], &b = lay[j];
            const bool overlap = a.y == b.y && a.x < b.x + b.w - 0.01f && b.x < a.x + a.w - 0.01f;
            if (overlap) std::printf("  keys %s and %s overlap\n", a.cap, b.cap);
            CHECK(!overlap);
        }
}

// Clicking a drawn key, then pressing another, moves that shortcut; Esc keeps it; a key the game keeps is refused.
TEST(keyboard_picture_click_a_key_to_change_it) {
    gh::Settings s;
    gh::KeyPicture p;
    p.open(false, 0);
    CHECK(p.is_open());
    const float vw = 854;
    auto spot = [&](const std::string& id) {
        for (const auto& sp : p.spots(vw)) if (sp.id == id) return sp.r;
        return SDL_FRect{};
    };
    const SDL_FRect c = spot("key:" + std::to_string(unsigned(SDLK_C)));
    CHECK(c.w > 20);
    // every drawn key and button sits inside the frame, and the frame inside the 480-high canvas
    const SDL_FRect f = p.frame(vw);
    CHECK(f.y >= 0 && f.y + f.h <= 480 && f.x >= 0 && f.x + f.w <= vw);
    for (const auto& sp : p.spots(vw)) CHECK(sp.r.x >= f.x && sp.r.y >= f.y && sp.r.x + sp.r.w <= f.x + f.w && sp.r.y + sp.r.h <= f.y + f.h);
    p.click(c.x + 4, c.y + 4, vw, s);
    CHECK(p.waiting());
    CHECK(p.key(SDLK_U, s, 1000) == "bound");
    CHECK(gh::bound_key(s, "condition") == SDLK_U);
    p.click(c.x + 4, c.y + 4, vw, s);  // C does nothing now
    CHECK(!p.waiting());
    const SDL_FRect g = spot("key:" + std::to_string(unsigned(SDLK_U)));
    p.click(g.x + 4, g.y + 4, vw, s);
    CHECK(p.waiting());
    CHECK(p.key(SDLK_ESCAPE, s, 2000).empty());  // Esc keeps it
    CHECK(gh::bound_key(s, "condition") == SDLK_U);
    CHECK(p.is_open());
    p.click(g.x + 4, g.y + 4, vw, s);
    CHECK(p.key(SDLK_F1, s, 3000).empty());  // kept by the game
    CHECK(gh::bound_key(s, "condition") == SDLK_U);
    const SDL_FRect t = spot("tab:1");
    p.click(t.x + 2, t.y + 2, vw, s);
    CHECK(p.tab() == 1);
    CHECK(gh::keypic_tab_for_screen("carlot", false) == 2 && gh::keypic_tab_for_screen("workshop", true) == 7);
    const SDL_FRect sv = spot("save");
    CHECK(p.click(sv.x + 2, sv.y + 2, vw, s) == "save");
    CHECK(p.key(SDLK_ESCAPE, s, 4000) == "done");
    CHECK(!p.is_open());
    // the 640-wide canvas fits too
    p.open(true, 0);
    const SDL_FRect f6 = p.frame(640);
    CHECK(f6.x >= 0 && f6.x + f6.w <= 640 && f6.y + f6.h <= 480);
    CHECK(!gh::mouse_uses(0, true, false).empty() && gh::mouse_uses(7, false, false)[0].what == "Take the photo");
}
