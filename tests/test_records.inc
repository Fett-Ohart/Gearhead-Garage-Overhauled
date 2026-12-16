#include <limits>
#include "records.h"
#include "keys.h"
#include "gamemenu.h"
#include "settings.h"
#include "mechanic.h"

TEST(records_counts_dates_and_save) {
    gh::Mechanic m;
    m.name = "Rec";
    CHECK(gh::stat(m, "earned") == 0);
    gh::add_stat(m, "earned", 1500);
    gh::add_stat(m, "earned", 250.5);
    gh::add_stat(m, "cars_sold");
    gh::add_stat(m, "earned", std::numeric_limits<double>::infinity());  // ignored
    gh::best_stat(m, "best_sale", 900);
    gh::best_stat(m, "best_sale", 400);  // smaller: kept the best
    gh::first_date(m, "since", "Dec 12 2026");
    gh::first_date(m, "since", "Jan 1 2030");  // set once
    CHECK(gh::stat(m, "earned") == 1750.5 && gh::stat(m, "cars_sold") == 1 && gh::stat(m, "best_sale") == 900);
    CHECK(m.dates["since"] == "Dec 12 2026");
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->stats == m.stats && back->dates == m.dates);
    // old saves have none: nothing written, nothing read
    gh::Mechanic old;
    CHECK(!old.to_json().contains("stats") && !old.to_json().contains("dates"));
    auto bad = m.to_json();
    bad["stats"] = {{"earned", "lots"}, {"cars_sold", 3}};
    bad["dates"] = {{"since", 5}};
    auto b2 = gh::Mechanic::from_json(bad);
    CHECK(b2 && b2->stats.size() == 1 && gh::stat(*b2, "cars_sold") == 3 && b2->dates.empty());
    // the Stats page: 34 lines (10 more from the gap check L3, 2 car shows, 2 diagnose jobs), numbers with commas, the start date last
    gh::add_stat(m, "spent", 1234567);
    auto lines = gh::stat_lines(m, 7);
    CHECK(lines.size() == 37 && lines.front().first == "Skill" && lines.front().second == "Learning");
    bool spent = false, photos = false;
    for (const auto& [k, v] : lines) {
        if (k == "Money Spent") spent = v == "$1,234,567";
        if (k == "Photos Taken") photos = v == "7";
    }
    CHECK(spent && photos && lines.back().second == "Dec 12 2026");
    CHECK(gh::date_today().size() >= 10);
}

TEST(records_photo_folder_and_order) {
    namespace fs = std::filesystem;
    const fs::path ud = fs::temp_directory_path() / "gh_records_test";
    fs::remove_all(ud);
    const std::string dir = gh::photo_dir(gh::u8str(ud), "Mr. A/B");
    CHECK(gh::u8str(gh::u8path(dir).filename()) == "Mr_ A_B");
    CHECK(gh::list_photos(dir).empty());  // no folder yet
    fs::create_directories(gh::u8path(dir));
    for (const char* n : {"002.png", "000.png", "1000.png", "010.png", "notes.txt", "abc.png", "001.PNG"})
        std::ofstream(gh::u8path(dir) / n) << "x";
    auto list = gh::list_photos(dir);
    CHECK(list.size() == 5);
    std::vector<std::string> names;
    for (const auto& p : list) names.push_back(gh::u8str(gh::u8path(p).filename()));
    CHECK((names == std::vector<std::string>{"000.png", "001.PNG", "002.png", "010.png", "1000.png"}));
    fs::remove_all(ud);
}

TEST(records_page_in_esc_menu) {
    gh::GameMenu m;
    gh::Settings s;
    auto center = [&](const std::string& id) {
        for (const auto& sp : m.spots())
            if (sp.id == id) return SDL_FPoint{sp.rect.x + sp.rect.w / 2, sp.rect.y + sp.rect.h / 2};
        return SDL_FPoint{-100, -100};
    };
    auto click = [&](const std::string& id) {
        SDL_FPoint p = center(id);
        m.mouse_down(p.x, p.y);
        return m.mouse_up(p.x, p.y, s);
    };
    auto has = [&](const std::string& id) { return center(id).x > -100; };
    m.open_menu(gh::GameMenu::Look::game);
    CHECK(!has("records"));  // nobody signed in / Original game: no button
    gh::GameMenu::Records r;
    r.stats = {{"Skill", "Novice"}, {"Cars Sold", "3"}};
    for (int i = 0; i < 8; ++i) r.photos.push_back("/nowhere/" + std::to_string(i) + ".png");
    m.set_records(r, true);
    m.open_menu(gh::GameMenu::Look::game);
    CHECK(has("records") && m.spots().size() == 5);
    const SDL_FRect f = m.frame();
    for (const auto& sp : m.spots())  // the menu grew to fit the extra button
        CHECK(sp.rect.y + sp.rect.h <= f.y + f.h);
    CHECK(click("records") == "changes" && m.page() == gh::GameMenu::Page::records && m.records_tab() == 0);
    CHECK(m.frame().w == 520 && m.frame().x >= 0);
    CHECK(!has("photo0"));  // Stats first
    CHECK(click("tab2") == "scroll" && m.records_tab() == 2);
    CHECK(has("photo0") && has("photo5") && !has("photo6"));  // six a page
    CHECK(click("next") == "scroll" && has("photo6") && has("photo7") && !has("photo0"));
    CHECK(click("next") == "scroll" && has("photo0"));  // wraps round
    CHECK(click("photo3") == "scroll" && m.photo_shown() == 3 && has("big"));
    CHECK(m.key(SDLK_RIGHT, s) == "scroll" && m.photo_shown() == 4);
    CHECK(m.key(SDLK_LEFT, s) == "scroll" && m.key(SDLK_LEFT, s) == "scroll" && m.photo_shown() == 2);
    CHECK(m.key(SDLK_ESCAPE, s) == "scroll" && m.photo_shown() == -1 && m.page() == gh::GameMenu::Page::records);
    for (const auto& sp : m.spots()) {
        const SDL_FRect g = m.frame();
        CHECK(sp.rect.x >= g.x && sp.rect.y >= g.y && sp.rect.x + sp.rect.w <= g.x + g.w && sp.rect.y + sp.rect.h <= g.y + g.h);
    }
    CHECK(m.key(SDLK_ESCAPE, s) == "back" && m.page() == gh::GameMenu::Page::menu);
    // fewer photos after a load: the page and the big photo stay in range
    m.open_records(gh::GameMenu::Look::game);
    CHECK(m.records_tab() == 2);  // the tab last looked at
    CHECK(m.key(SDLK_TAB, s) == "scroll" && m.records_tab() == 3);  // Titles
    CHECK(m.key(SDLK_TAB, s) == "scroll" && m.records_tab() == 4);  // Money (economy B3)
    CHECK(m.key(SDLK_TAB, s) == "scroll" && m.records_tab() == 5);  // Collection (U15)
    CHECK(m.key(SDLK_TAB, s) == "scroll" && m.records_tab() == 0 && m.key(SDLK_TAB, s) == "scroll" && m.records_tab() == 1);
    CHECK(m.key(SDLK_TAB, s) == "scroll" && m.records_tab() == 2);
    m.key(SDLK_RIGHT, s);  // page 2 of 2
    r.photos.resize(2);
    m.set_records(r, true);
    CHECK(has("photo0") && has("photo1"));
    CHECK(click("ok") == "back" && !m.open());  // opened by its key: OK closes it
    // its key: R, and it can be moved like the others
    CHECK(gh::key_action(s, SDLK_R) == "records");
}
