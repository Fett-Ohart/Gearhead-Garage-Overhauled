#include <fstream>
#include <iterator>
#include "saves.h"
#include "mechanic.h"

namespace {
std::string read_all(const std::filesystem::path& p) {
    std::ifstream f(p);
    return std::string(std::istreambuf_iterator<char>(f), {});
}
}  // namespace

TEST(save_slots_copy_and_restore_one_mechanic) {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "gh_saves_test";
    fs::remove_all(dir);
    fs::create_directories(dir / "paint");
    const std::string md = gh::u8str(dir);
    std::ofstream(dir / "0.json") << R"({"name":"A","cash":100,"skill":1})";
    std::ofstream(dir / "paint" / "0-1.png") << "car one";
    std::ofstream(dir / "paint" / "1-1.png") << "other mechanic";
    auto list = gh::list_saves(md, 0);
    CHECK(list.size() == 6 && !list[0].exists && list[3].id == "slot1");
    CHECK(gh::save_copy(md, 0, "slot1", "Dec 12  2:31 AM"));
    list = gh::list_saves(md, 0);
    CHECK(list[3].exists && list[3].cash == 100 && list[3].skill == 1 && list[3].when == "Dec 12  2:31 AM");
    // play on: more cash, a new car picture, the first one repainted
    std::ofstream(dir / "0.json") << R"({"name":"A","cash":900,"skill":2})";
    std::ofstream(dir / "paint" / "0-1.png") << "repainted";
    std::ofstream(dir / "paint" / "0-2.png") << "car two";
    CHECK(gh::load_copy(md, 0, "slot1"));
    CHECK(read_all(dir / "0.json").find("\"cash\":100") != std::string::npos);
    CHECK(read_all(dir / "paint" / "0-1.png") == "car one");
    CHECK(!fs::exists(dir / "paint" / "0-2.png"));
    CHECK(read_all(dir / "paint" / "1-1.png") == "other mechanic");  // other rows untouched
    CHECK(!gh::load_copy(md, 0, "slot2"));                              // empty slot: nothing happens
    // autosaves roll over: newest first, the oldest of three drops off
    for (int cash : {1, 2, 3, 4}) {
        std::ofstream(dir / "0.json") << "{\"cash\":" << cash << "}";
        CHECK(gh::autosave(md, 0, "t" + std::to_string(cash)));
    }
    list = gh::list_saves(md, 0);
    CHECK(list[0].cash == 4 && list[1].cash == 3 && list[2].cash == 2 && list[0].when == "t4");
    CHECK(list[3].cash == 100);  // the hand-made slot is kept
    CHECK(!gh::autosave(md, 5, "x"));  // no such mechanic
    gh::Roster r(dir);
    r.remove(0);
    CHECK(!fs::exists(dir / "saves" / "0") && !fs::exists(dir / "0.json"));
    CHECK(!gh::save_time_now().empty());
    fs::remove_all(dir);
}

TEST(saves_page_asks_before_loading_or_overwriting) {
    gh::GameMenu m;
    gh::Settings s;
    std::vector<gh::SaveInfo> list;
    for (const auto& id : gh::save_ids()) { gh::SaveInfo si; si.id = id; list.push_back(si); }
    list[0].exists = true;  // auto1
    list[3].exists = true;  // slot1
    m.set_saves(list);
    m.open_menu(gh::GameMenu::Look::game);
    auto click = [&](const std::string& id) {
        for (const auto& sp : m.spots())
            if (sp.id == id) { m.mouse_down(sp.rect.x + 1, sp.rect.y + 1); return m.mouse_up(sp.rect.x + 1, sp.rect.y + 1, s); }
        return std::string("missing");
    };
    CHECK(m.spots().size() == 5);  // Resume, Settings, Saves, Keys, Quit
    CHECK(click("saves") == "changes" && m.page() == gh::GameMenu::Page::saves);
    CHECK(click("save:slot2") == "save:slot2");                       // empty slot: saves at once
    CHECK(click("save:slot1") == "scroll" && click("save:slot1") == "save:slot1");  // used: asks first
    CHECK(click("load:auto1") == "scroll" && click("load:auto1") == "load:auto1");
    CHECK(click("load:auto2") == "missing");                          // nothing to load there
    CHECK(click("save:auto1") == "missing");                          // autosaves are not saved by hand
    CHECK(click("ok") == "back" && m.page() == gh::GameMenu::Page::menu);
    m.set_saves({});
    CHECK(m.spots().size() == 4);
}
