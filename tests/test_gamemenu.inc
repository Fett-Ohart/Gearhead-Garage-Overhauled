#include "gamemenu.h"
#include "changes.h"
#include "settings.h"

namespace {
SDL_FPoint centre_of(const gh::GameMenu& m, const std::string& id) {
    for (const auto& s : m.spots())
        if (s.id == id) return {s.rect.x + s.rect.w / 2, s.rect.y + s.rect.h / 2};
    return {-100, -100};
}
std::string click(gh::GameMenu& m, const std::string& id, gh::Settings& s) {
    SDL_FPoint p = centre_of(m, id);
    if (p.x < 0 && m.page() == gh::GameMenu::Page::settings)  // a row on another settings tab: open the tab it is on
        for (int t = 0; t < 5 && p.x < 0; ++t) {
            const SDL_FPoint tp = centre_of(m, "tab:" + std::to_string(t));
            m.mouse_down(tp.x, tp.y);
            m.mouse_up(tp.x, tp.y, s);
            p = centre_of(m, id);
        }
    m.mouse_down(p.x, p.y);
    return m.mouse_up(p.x, p.y, s);
}
}  // namespace

TEST(gamemenu_esc_menu_flow) {
    gh::GameMenu m;
    gh::Settings s;
    CHECK(!m.open());
    m.open_menu(gh::GameMenu::Look::game);
    CHECK(m.page() == gh::GameMenu::Page::menu && m.spots().size() == 4);  // Resume, Settings, Keys, Quit
    for (const auto& sp : m.spots()) {  // inside the frame and the 640x480 view
        SDL_FRect f = m.frame();
        CHECK(sp.rect.x >= f.x && sp.rect.y >= f.y && sp.rect.x + sp.rect.w <= f.x + f.w && sp.rect.y + sp.rect.h <= f.y + f.h);
    }
    CHECK(click(m, "keys", s) == "keypicture" && !m.open());  // the keyboard picture: the caller opens it
    m.open_menu(gh::GameMenu::Look::game);
    CHECK(click(m, "settings", s) == "settings" && m.page() == gh::GameMenu::Page::settings);
    CHECK(m.key(SDLK_ESCAPE, s) == "back" && m.page() == gh::GameMenu::Page::menu);  // back to the menu it came from
    CHECK(m.key(SDLK_ESCAPE, s) == "resume" && !m.open());
    m.open_menu(gh::GameMenu::Look::signin);
    CHECK(click(m, "quit", s) == "quit" && !m.open());
    m.open_settings(gh::GameMenu::Look::signin);  // straight from the sign-in button: OK closes it
    CHECK(click(m, "ok", s) == "back" && !m.open());
    m.open_menu(gh::GameMenu::Look::game);  // pressed on one button, let go on another: nothing
    SDL_FPoint a = centre_of(m, "resume"), b = centre_of(m, "quit");
    m.mouse_down(a.x, a.y);
    CHECK(m.mouse_up(b.x, b.y, s).empty() && m.open());
}

TEST(gamemenu_settings_rows_change_settings) {
    gh::GameMenu m;
    gh::Settings s;
    m.set_window_sizes(gh::window_sizes(1920, 1080, s.width, s.height));
    m.open_settings(gh::GameMenu::Look::game);
    for (const auto& sp : m.spots()) {
        SDL_FRect f = m.frame();
        CHECK(sp.rect.x >= f.x && sp.rect.y >= f.y && sp.rect.x + sp.rect.w <= f.x + f.w && sp.rect.y + sp.rect.h <= f.y + f.h);
    }
    CHECK(click(m, "screen+", s) == "screen" && s.fullscreen);
    CHECK(click(m, "screen-", s) == "screen" && !s.fullscreen);
    CHECK(click(m, "scale+", s) == "scale" && s.scale == "smooth");
    CHECK(click(m, "scale+", s) == "scale" && s.scale == "pixel");
    CHECK(click(m, "scale+", s) == "scale" && s.scale == "sharp");
    CHECK(click(m, "scale-", s) == "scale" && s.scale == "pixel");
    CHECK(click(m, "vsync+", s) == "vsync" && !s.vsync);
    CHECK(m.value_text("fps", s) == "Off");
    for (int want : {60, 75, 120, 144, 240, 0}) CHECK(click(m, "fps+", s) == "fps" && s.fps_cap == want);
    CHECK(click(m, "fps-", s) == "fps" && s.fps_cap == 240);
    CHECK(m.value_text("fps", s) == "240 fps");
    s.fps_cap = 100;  // typed into settings.ini: steps to its neighbors
    CHECK(click(m, "fps+", s) == "fps" && s.fps_cap == 120);
    s.fps_cap = 100;
    CHECK(click(m, "fps-", s) == "fps" && s.fps_cap == 75);
    s.fps_cap = 30;
    CHECK(click(m, "fps-", s) == "fps" && s.fps_cap == 0);
    s.fps_cap = 0;
    CHECK(click(m, "art+", s) == "art" && s.art == "original");
    CHECK(m.value_text("art", s) == "Original");
    CHECK(click(m, "sound-", s) == "sound" && s.sound_volume == 90);
    CHECK(click(m, "sound+", s) == "sound" && s.sound_volume == 100);
    CHECK(click(m, "sound+", s).empty() && s.sound_volume == 100);  // already at the top
    s.music_volume = 0;
    CHECK(click(m, "music-", s).empty() && s.music_volume == 0);
    s.music_volume = 37;  // odd values from a hand-edited file snap to the tens
    CHECK(click(m, "music+", s) == "music" && s.music_volume == 50);
    CHECK(click(m, "size+", s) == "size" && s.width == 1600 && s.height == 900);
    CHECK(click(m, "size-", s) == "size" && s.width == 1280 && s.height == 960);
    // Keys: Down picks the next row, Right steps it.
    m.open_settings(gh::GameMenu::Look::game);
    m.key(SDLK_DOWN, s);
    CHECK(m.key(SDLK_RIGHT, s) == "screen" && s.fullscreen);
    CHECK(m.key(SDLK_RETURN, s) == "back" && !m.open());
}

TEST(gamemenu_window_sizes) {
    auto v = gh::window_sizes(1920, 1080, 1280, 960);
    CHECK(!v.empty() && v.front().x == 640);
    for (auto p : v) CHECK(p.x <= 1920 && p.y <= 1080);
    auto w = gh::window_sizes(1920, 1080, 1700, 1000);  // the player's own size stays in the list
    CHECK(std::any_of(w.begin(), w.end(), [](SDL_Point p) { return p.x == 1700 && p.y == 1000; }));
    auto u = gh::window_sizes(0, 0, 0, 0);  // display unknown: all of them
    CHECK(u.size() == 14);
    auto t = gh::window_sizes(500, 400, 0, 0);  // tiny display: still one
    CHECK(t.size() == 1);
}

TEST(gamemenu_display_modes_and_monitor_sizes) {
    // the monitor's own modes join the list (a 4K monitor on a scaled desktop reports smaller bounds)
    auto v = gh::window_sizes(2560, 1440, 1280, 960, {{3840, 2160}, {3440, 1440}, {1280, 720}});
    CHECK(std::any_of(v.begin(), v.end(), [](SDL_Point p) { return p.x == 3840 && p.y == 2160; }));
    CHECK(std::any_of(v.begin(), v.end(), [](SDL_Point p) { return p.x == 3440 && p.y == 1440; }));
    CHECK(std::count_if(v.begin(), v.end(), [](SDL_Point p) { return p.x == 1280 && p.y == 720; }) == 1);
    // Display: Windowed -> Borderless -> Fullscreen -> Windowed, and back
    gh::GameMenu m;
    gh::Settings s;
    CHECK(m.value_text("screen", s) == "Windowed");
    m.change("screen", 1, s);
    CHECK(s.fullscreen && !s.exclusive && m.value_text("screen", s) == "Borderless");
    m.change("screen", 1, s);
    CHECK(s.fullscreen && s.exclusive && m.value_text("screen", s) == "Fullscreen");
    m.change("screen", 1, s);
    CHECK(!s.fullscreen && m.value_text("screen", s) == "Windowed");
    m.change("screen", -1, s);
    CHECK(s.fullscreen && s.exclusive);
    const gh::Settings r = gh::Settings::parse(s.to_text());  // saved and read back
    CHECK(r.fullscreen && r.exclusive);
}

TEST(original_cars_swap_left_and_right) {
    CHECK(gh::swap_left_right("Back Left Fender", true) == "Back Right Fender");
    CHECK(gh::swap_left_right("Front Right Door", true) == "Front Left Door");
    CHECK(gh::swap_left_right("Can you fix my Back Left Fender?", false) == "Can you fix my Back Right Fender?");
    CHECK(gh::swap_left_right("That's all right. Turn left.", false) == "That's all right. Turn left.");
    CHECK(gh::swap_left_right("Lefty Righteous", true) == "Lefty Righteous");
    CHECK(gh::swap_left_right("Left and Right Boosters", true) == "Left and Right Boosters");
    CHECK(gh::swap_left_right("Change the back left wheel, then turn left.", false) == "Change the back right wheel, then turn left.");
    CHECK(gh::mirrored_original(4) && !gh::mirrored_original(281));
}

TEST(gamemenu_game_switch_and_changes_list) {
    gh::GameMenu m;
    gh::Settings s;
    CHECK(s.updated() && s.upscaled_art());
    m.open_settings(gh::GameMenu::Look::game);
    CHECK(m.value_text("game", s) == "Overhauled");
    // Classic (Fett, Dec 16): the 1999 game, but the upscaled art stays (F4 / Artwork still switch it)
    CHECK(click(m, "game+", s) == "game" && s.original_game && s.upscaled_art() && s.art == "upscaled");
    CHECK(m.value_text("game", s) == "Classic");
    CHECK(gh::Settings::parse(s.to_text()).original_game);
    CHECK(click(m, "game-", s) == "game" && !s.original_game);
    CHECK(click(m, "changes+", s) == "changes" && m.page() == gh::GameMenu::Page::changes);
    for (const auto& sp : m.spots()) {
        SDL_FRect f = m.frame();
        CHECK(sp.rect.x >= f.x && sp.rect.y >= f.y && sp.rect.x + sp.rect.w <= f.x + f.w && sp.rect.y + sp.rect.h <= f.y + f.h);
    }
    CHECK(click(m, "line2", s) == "scroll");
    for (int i = 0; i < 200; ++i) m.wheel(-1);  // scrolled to the end: the last line shows
    bool last_shown = false;
    for (const auto& sp : m.spots()) last_shown |= sp.id == "line" + std::to_string(gh::changes().size() - 1);
    CHECK(last_shown);
    for (int i = 0; i < 200; ++i) m.key(SDLK_UP, s);  // the picked line pulls the list back to the top
    CHECK(m.spots().front().id == "line0");
    CHECK(m.key(SDLK_ESCAPE, s) == "back" && m.page() == gh::GameMenu::Page::settings);
    // The list itself: names short enough, nothing the sign-in font can't draw, switched ones first.
    bool added_seen = false;
    for (const auto& c : gh::changes()) {
        CHECK(std::string(c.name).find('\'') == std::string::npos && std::string(c.about).find('\'') == std::string::npos);
        CHECK(!(added_seen && c.switched));
        added_seen |= !c.switched;
    }
}

TEST(gamemenu_first_launch_choice) {
    using P = gh::GameMenu::Page;
    gh::Settings s;
    CHECK(!s.game_chosen && !gh::Settings::parse("").game_chosen);
    gh::GameMenu m;
    m.open_setup(gh::GameMenu::Look::signin, s);
    CHECK(m.page() == P::setup && m.spots().size() == 2);
    const SDL_FRect f = m.frame();
    for (const auto& sp : m.spots())  // both plates inside the box, the box inside the 640x480 view
        CHECK(sp.rect.x >= f.x && sp.rect.y >= f.y && sp.rect.x + sp.rect.w <= f.x + f.w && sp.rect.y + sp.rect.h <= f.y + f.h);
    CHECK(f.x >= 0 && f.y >= 0 && f.x + f.w <= 640 && f.y + f.h <= 480);
    CHECK(m.key(SDLK_ESCAPE, s).empty() && m.open());  // a choice has to be made
    CHECK(click(m, "original", s) == "game" && !m.open() && s.original_game && s.game_chosen);
    auto back = gh::Settings::parse(s.to_text());  // remembered: asked only once
    CHECK(back.game_chosen && back.original_game);
    // Keys: the current game is marked; arrows move the mark, Enter takes it.
    m.open_setup(gh::GameMenu::Look::signin, s);
    CHECK(m.key(SDLK_RIGHT, s) == "scroll" && m.key(SDLK_RETURN, s) == "game" && !s.original_game && !m.open());
    gh::Settings fresh;
    m.open_setup(gh::GameMenu::Look::signin, fresh);
    CHECK(m.key(SDLK_RETURN, fresh) == "game" && !fresh.original_game && fresh.game_chosen);  // Enter alone = Enhanced
    std::vector<std::string> probs;
    gh::Settings::parse("game_chosen = perhaps\n", &probs);
    CHECK(probs.size() == 1);
}

TEST(settings_tabs_reset_and_find) {
    gh::GameMenu m;
    gh::Settings s;
    m.open_settings(gh::GameMenu::Look::game);
    CHECK(m.tab() == 0 && gh::GameMenu::tab_names().size() == 5);
    CHECK(gh::GameMenu::tab_names()[4] == "Access");
    auto has = [&](const std::string& row) {
        const auto r = m.rows();
        return std::find(r.begin(), r.end(), row) != r.end();
    };
    CHECK(has("scale") && !has("sound") && !has("drag"));
    CHECK(click(m, "tab:3", s) == "scroll" && m.tab() == 3 && has("keys") && has("drag") && !has("scale"));
    CHECK(click(m, "drag+", s) == "drag" && s.drag_lock && m.value_text("drag", s) == "On");
    gh::bind_key(s, "catalog", SDLK_U);
    CHECK(click(m, "reset", s) == "reset" && !s.drag_lock && gh::bound_key(s, "catalog") == SDLK_B);
    CHECK(m.key(SDLK_TAB, s) == "scroll" && m.tab() == 4 && has("tips"));
    s.colorblind = true; s.tooltips = true;
    CHECK(click(m, "reset", s) == "reset" && !s.colorblind && !s.tooltips);
    // Reset on Look keeps the window and Game keeps Enhanced/Original
    s.width = 1600; s.height = 900; s.scale = "pixel"; s.original_game = true; s.holidays = "off";
    m.reset_tab(0, s);
    m.reset_tab(2, s);
    CHECK(s.width == 1600 && s.scale == "sharp" && s.original_game && s.holidays == "full");
    s.original_game = false;
    // typing finds a setting on any tab; Backspace and Esc take it back
    for (SDL_Keycode k : {SDLK_H, SDLK_O, SDLK_L}) CHECK(m.key(k, s) == "scroll");
    CHECK(m.find() == "hol" && m.rows() == std::vector<std::string>({"holidays"}));
    CHECK(click(m, "holidays+", s) == "holidays" && s.holidays == "lines");
    bool reset_shown = false;
    for (const auto& sp : m.spots()) reset_shown |= sp.id == "reset";
    CHECK(!reset_shown);  // no Reset while searching
    CHECK(m.key(SDLK_BACKSPACE, s) == "scroll" && m.find() == "ho");
    CHECK(m.key(SDLK_ESCAPE, s) == "scroll" && m.find().empty() && m.open());
    for (SDL_Keycode k : {SDLK_Q, SDLK_X, SDLK_Z}) m.key(k, s);
    CHECK(m.rows().empty() && m.key(SDLK_DOWN, s).empty() && m.key(SDLK_LEFT, s).empty());
    m.key(SDLK_ESCAPE, s);
    // every tab's rows sit inside the frame, above the search line and the buttons
    for (int t = 0; t < 5; ++t) {
        click(m, "tab:" + std::to_string(t), s);
        const auto sp = m.spots();
        float lowest = 0;
        for (const auto& x : sp) if (x.id != "ok" && x.id != "reset") lowest = std::max(lowest, x.rect.y + x.rect.h);
        CHECK(lowest <= m.frame().y + m.frame().h - 72);
    }
    m.key(SDLK_ESCAPE, s);
    CHECK(!m.open());
}
