#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

#include "changes.h"
#include "editor.h"
#include "gifwrite.h"
#include "font.h"
#include "keys.h"
#include "manual.h"
#include "tooltips.h"

namespace {
nlohmann::json manual_json() {
    std::ifstream f(gh::u8path(GH_SOURCE_DIR) / "data" / "manual" / "manual.json");
    std::stringstream ss;
    ss << f.rdbuf();
    return nlohmann::json::parse(ss.str(), nullptr, false);
}
SDL_FPoint manual_centre(const gh::Manual& m, const std::string& id) {
    for (const auto& s : m.spots())
        if (s.id == id) return {s.rect.x + s.rect.w / 2, s.rect.y + s.rect.h / 2};
    return {-100, -100};
}
std::string manual_click(gh::Manual& m, const std::string& id) {
    SDL_FPoint p = manual_centre(m, id);
    m.mouse_down(p.x, p.y);
    return m.mouse_up(p.x, p.y);
}
}  // namespace

TEST(manual_loads_and_every_page_fits) {
    gh::Manual m;
    std::string why;
    CHECK(m.load(manual_json(), &why));
    if (!why.empty()) std::printf("  manual: %s\n", why.c_str());
    CHECK(!m.pages().empty() && m.tabs().size() <= 6);
    gh::AssetPack pack;
    if (!pack.open(GH_DEFAULT_ASSETS)) { std::puts("skip: no assets"); return; }
    gh::Fonts fonts;
    CHECK(fonts.load(pack));
    why.clear();
    CHECK(m.fits(fonts, &why));
    if (!why.empty()) std::printf("  does not fit: %s\n", why.c_str());
    for (const auto& p : m.pages()) {  // every picture named is in the data folder
        for (const gh::ManualMedia* md : {&p.pic, &p.clip}) {
            if (md->empty()) continue;
            CHECK(md->file.rfind("manual/", 0) == 0);
            std::error_code ec;
            const bool there = std::filesystem::is_regular_file(gh::u8path(GH_SOURCE_DIR) / "data" / gh::u8path(md->frames ? md->frame_path(0) : md->file), ec);
            if (!there) std::printf("  missing picture %s\n", md->file.c_str());
            CHECK(there);
        }
    }
}

TEST(manual_refuses_bad_files) {
    gh::Manual m;
    std::string why;
    auto j = nlohmann::json::parse(R"({"tabs":[{"id":"a","sections":["S"]}],"pages":[{"id":"p","tab":"b","section":"S","title":"T"}]})");
    CHECK(!m.load(j, &why) && why.find("unknown tab") != std::string::npos);
    j = nlohmann::json::parse(R"({"tabs":[{"id":"a","sections":["S"]}],"pages":[{"id":"p","tab":"a","section":"X","title":"T"}]})");
    CHECK(!m.load(j, &why) && why.find("unknown section") != std::string::npos);
    j = nlohmann::json::parse(R"({"tabs":[{"id":"a","sections":["S"]}],"pages":[{"id":"p","tab":"a","section":"S","title":"T"},{"id":"p","tab":"a","section":"S","title":"U"}]})");
    CHECK(!m.load(j, &why) && why.find("twice") != std::string::npos);
    j = nlohmann::json::parse(R"({"tabs":[{"id":"a","sections":["S"]}],"pages":[{"id":"p","tab":"a","section":"S","title":"T","see":["q"]}]})");
    CHECK(!m.load(j, &why) && why.find("see unknown") != std::string::npos);
    j = nlohmann::json::parse(R"({"tabs":[{"id":"a","side":"left"},{"id":"b","side":"left"},{"id":"c","side":"left"},{"id":"d","side":"left"}],"pages":[]})");
    CHECK(!m.load(j, &why));
    CHECK(!m.load(nlohmann::json::parse("[]"), &why));
}

TEST(manual_book_flow) {
    auto j = nlohmann::json::parse(R"({
      "tabs":[{"id":"one","label":"ONE","side":"left","sections":["A","B"]},{"id":"two","label":"TWO","sections":["C"]}],
      "pages":[
        {"id":"p1","tab":"one","section":"A","title":"Bolts","basics":["Undo the bolts."],"screens":["workshop"],"see":["p3"]},
        {"id":"p2","tab":"one","section":"B","title":"Paint","basics":["Spray the car."],"words":["color"]},
        {"id":"p3","tab":"two","section":"C","title":"Lot","basics":["Buy a car."]},
        {"id":"p4","tab":"two","section":"C","title":"Secret","basics":["Later bolts."],"unlock":"chapter2"}]})");
    gh::Manual m;
    CHECK(m.load(j));
    bool ch2 = false;
    m.set_unlocked([&](const std::string& u) { return u == "chapter2" && ch2; });
    m.open("workshop");  // the page made for this screen
    CHECK(m.is_open() && m.page_id() == "p1" && m.tab_id() == "one");
    for (const auto& s : m.spots())  // everything inside the 640x480 view
        CHECK(s.rect.x >= 0 && s.rect.y >= 0 && s.rect.x + s.rect.w <= 640 && s.rect.y + s.rect.h <= 480);
    CHECK(manual_click(m, "next") == "turn" && m.page_id() == "p2");
    CHECK(manual_click(m, "next") == "turn" && m.page_id().empty() && m.tab_id() == "two");  // tab two's contents
    CHECK(manual_click(m, "next") == "turn" && m.page_id() == "p3");
    CHECK(manual_click(m, "next") == "turn" && m.page_id().empty() && m.tab_id() == "one");  // secret skipped, round to the start
    CHECK(m.key(SDLK_LEFT) == "turn" && m.page_id() == "p3");
    ch2 = true;
    CHECK(m.tab_pages("two").size() == 2 && m.search("bolts").size() == 2);
    ch2 = false;
    CHECK(m.tab_pages("two").size() == 1 && m.search("bolts").size() == 1 && m.search("color").size() == 1);
    // Contents rows, tabs, Back.
    CHECK(manual_click(m, "tab:one") == "turn" && m.tab_id() == "one" && m.page_id().empty());
    CHECK(manual_click(m, "page:p2") == "turn" && m.page_id() == "p2");
    CHECK(manual_click(m, "back") == "turn" && m.page_id().empty() && m.tab_id() == "one");
    CHECK(manual_click(m, "back") == "turn" && m.page_id() == "p3");
    // Marks.
    CHECK(manual_click(m, "mark") == "mark" && m.marks() == std::vector<std::string>{"p3"});
    CHECK(manual_click(m, "tab:one") == "turn" && manual_click(m, "marked") == "turn" && m.marked().size() == 1);
    CHECK(manual_click(m, "page:p3") == "turn" && manual_click(m, "mark") == "mark" && m.marks().empty());
    // Find: '/' then letters; the '/' itself is not typed; Esc clears, Esc again closes.
    CHECK(m.key(SDLK_SLASH) == "find" && m.typing());
    m.text("/");
    m.text("paint");
    CHECK(m.find_text() == "paint" && m.search(m.find_text()).size() == 1);
    CHECK(m.key(SDLK_RETURN) == "find" && !m.typing());
    CHECK(manual_click(m, "page:p2") == "turn" && m.page_id() == "p2" && m.find_text().empty());
    // See also, the big picture, closing.
    m.open_page("p1");
    CHECK(manual_click(m, "see:p3") == "" || m.page_id() == "p1");  // links need fonts to have a place
    CHECK(m.key(SDLK_ESCAPE) == "close" && !m.is_open());
    m.open("nowhere");  // no page for this screen: where we left off
    CHECK(m.page_id() == "p1");
    CHECK(manual_click(m, "close") == "close" && !m.is_open());
}

TEST(manual_settings_keys_and_menu) {
    gh::Settings s;
    CHECK(!s.tooltips && s.manual_marks.empty());
    s.tooltips = true;
    s.manual_marks = {"air_ratchet", "catalog"};
    gh::Settings t = gh::Settings::parse(s.to_text());
    CHECK(t.tooltips && t.manual_marks == s.manual_marks);
    CHECK(gh::bound_key(s, "manual") == SDLK_M);
    gh::GameMenu menu;
    menu.open_menu(gh::GameMenu::Look::game);
    CHECK(menu.spots().size() == 4);
    menu.set_manual(true);
    menu.open_menu(gh::GameMenu::Look::game);
    CHECK(click(menu, "manual", s) == "manual" && !menu.open());
    menu.open_settings(gh::GameMenu::Look::game);  // the Tooltips row
    CHECK(menu.value_text("tips", s) == "On" && menu.change("tips", 1, s) == "tips" && !s.tooltips);
    for (const auto& sp : menu.spots()) {
        SDL_FRect f = menu.frame();
        CHECK(sp.rect.y + sp.rect.h <= f.y + f.h && f.y >= 0 && f.y + f.h <= 480);
    }
}

TEST(manual_first_launch_tick_and_tooltips) {
    gh::GameMenu menu;
    gh::Settings s;
    menu.set_manual(true);
    menu.open_setup(gh::GameMenu::Look::signin, s);
    CHECK(click(menu, "manual_tick", s) == "scroll");
    CHECK(click(menu, "enhanced", s) == "game" && !menu.open() && menu.take_manual_request() && !menu.take_manual_request());
    menu.open_setup(gh::GameMenu::Look::signin, s);  // ticked, but Original: no Manual (it is part of Enhanced)
    CHECK(click(menu, "original", s) == "game" && !menu.take_manual_request());
    menu.open_setup(gh::GameMenu::Look::signin, s);
    CHECK(click(menu, "manual_tick", s) == "scroll" && click(menu, "enhanced", s) == "game" && !menu.take_manual_request());
    gh::Tooltips t;
    auto j = nlohmann::json::parse(R"({"workshop":{"get_a_job":{"name":"Get A Job","line":"Next car.","key":"jobhelp"}},"*":{"exit":{"name":"Exit"}}})");
    CHECK(t.load(j) && t.size() == 2);
    CHECK(t.find("workshop", "get_a_job") && t.find("carlot", "exit") && !t.find("carlot", "get_a_job"));
    t.hover("workshop", "get_a_job", 1000);
    CHECK(!t.shown(1000 + gh::Tooltips::kDelayMs - 1) && t.shown(1000 + gh::Tooltips::kDelayMs));
    t.hover("workshop", "get_a_job", 5000);  // the same thing: the clock keeps running
    CHECK(t.shown(5000));
    t.hover("workshop", "", 5000);
    CHECK(!t.shown(9000));
    CHECK(!t.load(nlohmann::json::parse(R"({"a":{"b":{"line":"no name"}}})")));
    // The real file: every key named is a real shortcut, every screen and button exists.
    std::ifstream f(gh::u8path(GH_SOURCE_DIR) / "data" / "manual" / "tooltips.json");
    std::stringstream ss;
    ss << f.rdbuf();
    std::string why;
    CHECK(t.load(nlohmann::json::parse(ss.str(), nullptr, false), &why) && t.size() > 50);
    for (const auto& [screen, list] : t.all())
        for (const auto& [id, tip] : list) {
            if (tip.key.empty()) continue;
            bool known = false;
            for (const auto& a : gh::key_actions()) known = known || tip.key == a.id;
            if (!known) std::printf("  tooltip %s/%s: unknown key %s\n", screen.c_str(), id.c_str(), tip.key.c_str());
            CHECK(known);
        }
}

TEST(manual_record_option) {  // --record DIR:FROM_MS:EVERY_MS:COUNT, used by tools/manual_shots.py
    auto o = gh::parse_options({"--record", "clips/x:200:3:40"});
    CHECK(o.error.empty());
    CHECK(o.record == "clips/x");
    CHECK(o.record_from == 200 && o.record_every == 3 && o.record_count == 40);
    CHECK(gh::parse_options({"--record", "c:/x:1:1:1"}).record == "c:/x");
    CHECK(!gh::parse_options({"--record", "x:1:0:4"}).error.empty());
    CHECK(!gh::parse_options({"--record", "x:1:2"}).error.empty());
    CHECK(!gh::parse_options({"--record", ":1:2:3"}).error.empty());
    CHECK(!gh::parse_options({"--record", "x:a:2:3"}).error.empty());
    CHECK(gh::parse_options({}).record.empty());
}

TEST(manual_live_page_rows) {  // the Customer book style page: rows from the game, stepped through with TURN PAGE
    auto j = nlohmann::json::parse(R"({
      "tabs":[{"id":"one","label":"ONE","sections":["A"]}],
      "pages":[{"id":"people","tab":"one","section":"A","title":"Customers","basics":["Everyone you have met."],"live":"customers"},
               {"id":"after","tab":"one","section":"A","title":"After","basics":["x"]}]})");
    gh::Manual m;
    CHECK(m.load(j));
    CHECK(m.find_page("people")->live == "customers" && m.find_page("people")->live_empty == "Nobody yet.");
    gh::AssetPack pack;
    if (!pack.open(GH_DEFAULT_ASSETS)) { std::puts("skip: no assets"); return; }
    gh::Fonts fonts;
    CHECK(fonts.load(pack));
    m.set_fonts(&fonts);
    CHECK(m.fits(fonts));
    CHECK(!m.visible(*m.find_page("people")) && m.tab_pages("one").size() == 1);  // hidden until the game fills it
    m.set_live("customers", [] { return std::vector<gh::ManualEntry>{}; });
    CHECK(m.tab_pages("one").size() == 2);
    m.open_page("people");
    CHECK(m.page_id() == "people");
    CHECK(manual_click(m, "next") == "turn" && m.page_id() == "after");  // no rows yet: straight on
    int n = 40;
    m.set_live("customers", [&] {
        std::vector<gh::ManualEntry> v;
        for (int i = 0; i < n; ++i) v.push_back({"gfx/Gfx24/faces/face1.png", "Customer " + std::to_string(i), {"3 jobs", "Happy"}});
        return v;
    });
    CHECK(m.fits(fonts));
    m.open_page("people");
    int steps = 0;
    while (m.page_id() == "people" && steps < 30) { CHECK(manual_click(m, "next") == "turn"); ++steps; }
    CHECK(steps >= 3 && steps < 30 && m.page_id() == "after");  // 40 rows take a few spreads
    CHECK(manual_click(m, "prev") == "turn" && m.page_id() == "people");
    m.open_page("people");
    CHECK(m.live_at() == 0);
    manual_click(m, "next");
    const int second = m.live_at();
    CHECK(second > 0 && m.page_id() == "people");
    manual_click(m, "next");
    CHECK(m.live_at() > second);
    manual_click(m, "prev");
    CHECK(m.live_at() == second);
    manual_click(m, "prev");
    CHECK(m.live_at() == 0 && m.page_id() == "people");
}

TEST(manual_build_check_every_change_has_a_page) {  // F4: a Changes list entry without a Manual page fails the build
    gh::Manual m;
    CHECK(m.load(manual_json()));
    for (const auto& c : gh::changes()) {
        bool listed = false;
        for (const auto& [title, page] : m.covers()) listed = listed || title == c.name;
        if (!listed) std::printf("  Changes entry '%s' has no Manual page: add one, or list it under covers in data/manual/manual.json\n", c.name);
        CHECK(listed);
    }
    for (const auto& [title, page] : m.covers()) {  // and no stale names
        bool there = false;
        for (const auto& c : gh::changes()) there = there || title == c.name;
        if (!there) std::printf("  covers lists '%s', which is not in the Changes list\n", title.c_str());
        CHECK(there);
    }
    auto j = nlohmann::json::parse(R"({"tabs":[{"id":"a","sections":["S"]}],"pages":[{"id":"p","tab":"a","section":"S","title":"T"}],"covers":{"X":"q"}})");
    std::string why;
    CHECK(!m.load(j, &why) && why.find("unknown page") != std::string::npos);
}

TEST(gif_writer_makes_a_looping_gif) {  // G1: the Car Editor's turntable clip
    const int w = 40, h = 30;
    std::vector<std::vector<uint8_t>> frames;
    for (int f = 0; f < 3; ++f) {
        std::vector<uint8_t> px(size_t(w) * h * 4);
        for (int i = 0; i < w * h; ++i) {
            px[size_t(i) * 4] = uint8_t((i * 7 + f * 40) & 255);
            px[size_t(i) * 4 + 1] = uint8_t((i / w) * 8);
            px[size_t(i) * 4 + 2] = uint8_t(255 - f * 60);
            px[size_t(i) * 4 + 3] = 255;
        }
        frames.push_back(px);
    }
    const auto g = gh::encode_gif(frames, w, h, 6);
    CHECK(g.size() > 800 && std::string(g.begin(), g.begin() + 6) == "GIF89a" && g.back() == 0x3B);
    CHECK(g[6] == w && g[8] == h);
    CHECK(std::search(g.begin(), g.end(), std::begin("NETSCAPE2.0") , std::end("NETSCAPE2.0") - 1) != g.end());
    CHECK(gh::encode_gif({}, w, h, 6).empty());
    const auto big = gh::encode_gif({std::vector<uint8_t>(size_t(320) * 240 * 4, 128)}, 320, 240, 6);  // a long run fills the code table
    CHECK(big.size() > 100 && big.back() == 0x3B);
    const std::string path = gh::u8str(std::filesystem::temp_directory_path() / "gh_test_turntable.gif");
    CHECK(gh::write_gif(path, frames, w, h, 6));
    CHECK(std::filesystem::file_size(gh::u8path(path)) == g.size());
}

TEST(manual_extra_pages_for_own_vehicles) {  // G3: owner's manual pages made by the game
    auto j = nlohmann::json::parse(R"({
      "tabs":[{"id":"maker","label":"M","sections":["Car Editor","Your Vehicles"]},{"id":"work","label":"W","sections":["A"]}],
      "pages":[{"id":"ed","tab":"maker","section":"Car Editor","title":"Editor","basics":["x"]},
               {"id":"w","tab":"work","section":"A","title":"Work","basics":["y"]}]})");
    gh::Manual m;
    CHECK(m.load(j));
    gh::ManualPage p;
    p.id = "own:hotrod"; p.tab = "maker"; p.section = "Your Vehicles"; p.title = "My Hot Rod"; p.basics = {"Built in a weekend."};
    p.depth = {"Check the oil before every drive."};
    p.pic = {"/tmp/nowhere/owners.png", "My Hot Rod", 0, 100, {}};
    gh::ManualPage bad = p;
    bad.id = "own:bad"; bad.section = "Nope";
    gh::ManualPage dup = p;
    dup.id = "ed";
    m.set_extra_pages({p, bad, dup});
    CHECK(m.pages().size() == 3 && m.tab_pages("maker").size() == 2 && m.tab_pages("maker")[1]->id == "own:hotrod");
    CHECK(m.search("oil").size() == 1);
    m.open_page("own:hotrod");
    CHECK(m.page_id() == "own:hotrod");
    m.set_extra_pages({});  // the vehicle went away: its page too, and the book is still open somewhere sensible
    CHECK(m.pages().size() == 2 && !m.find_page("own:hotrod") && m.page_id().empty());
    gh::AssetPack pack;
    if (!pack.open(GH_DEFAULT_ASSETS)) return;
    gh::Fonts fonts;
    CHECK(fonts.load(pack));
    auto filler = [](size_t n) {  // ordinary words up to the editor's limit
        std::string t;
        while (t.size() < n) t += "Check the oil, the tires and the brakes. ";
        return t.substr(0, n);
    };
    p.basics = {filler(gh::CarEditor::kVehicleAboutMax)};
    p.depth = {filler(gh::CarEditor::kOwnersMax)};
    m.set_extra_pages({p});
    std::string why;
    CHECK(m.fits(fonts, &why));
    if (!why.empty()) std::printf("  own page does not fit: %s\n", why.c_str());
}

namespace {
// The Changes entry as it was when its Manual page was last checked (data/manual/reviewed.json).
std::string change_stamp(const gh::Change& c) {
    uint32_t h = 2166136261u;
    auto eat = [&](const char* s) { for (; *s; ++s) { h ^= uint8_t(*s); h *= 16777619u; } };
    eat(c.name); eat("\n"); eat(c.about); eat(c.switched ? "1" : "0");
    char b[9];
    std::snprintf(b, sizeof b, "%08x", h);
    return b;
}
std::string file_text(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}
}  // namespace

// Nothing stale in the Manual (Fett: a feature changed or taken out must not stay in the Manual):
// a Changes entry whose text changed fails until its page (text, picture, clip) is checked again and its stamp
// in data/manual/reviewed.json updated; every picture and clip named exists and every one on disk is used;
// every shot in shots.json is used by a page; every tooltip names a button that is still in the game.
TEST(manual_nothing_stale) {
    namespace fs = std::filesystem;
    const fs::path dir = gh::u8path(GH_SOURCE_DIR) / "data" / "manual";
    gh::Manual m;
    CHECK(m.load(manual_json()));
    auto rv = nlohmann::json::parse(file_text(dir / "reviewed.json"), nullptr, false);
    CHECK(rv.is_object());
    std::set<std::string> names;
    for (const auto& c : gh::changes()) {
        names.insert(c.name);
        const std::string now = change_stamp(c);
        std::string page = "none";
        for (const auto& [title, p] : m.covers()) if (title == c.name) page = p;
        const bool same = rv.is_object() && rv.contains(c.name) && rv[c.name] == now;
        if (!same)
            std::printf("  Changes entry '%s' is new or changed: check Manual page '%s' (text, picture, clip, tooltips)"
                        ", then set \"%s\": \"%s\" in data/manual/reviewed.json\n", c.name, page.c_str(), c.name, now.c_str());
        CHECK(same);
    }
    if (rv.is_object())
        for (const auto& [k, v] : rv.items()) {
            if (!names.count(k)) std::printf("  reviewed.json lists '%s', which is not in the Changes list: take it out (and its page if the feature is gone)\n", k.c_str());
            CHECK(names.count(k) == 1);
        }
    // pictures and clips: named ones exist, files on disk are used
    std::set<std::string> used;
    auto strip = [](std::string f) { return f.rfind("manual/", 0) == 0 ? f.substr(7) : f; };
    for (const auto& p : m.pages()) {
        if (!p.pic.file.empty()) {
            used.insert(strip(p.pic.file));
            if (!fs::exists(dir / strip(p.pic.file))) std::printf("  page %s: picture %s is missing\n", p.id.c_str(), p.pic.file.c_str());
            CHECK(fs::exists(dir / strip(p.pic.file)));
        }
        if (!p.clip.file.empty()) {
            used.insert(strip(p.clip.file));
            for (int i = 0; i < std::max(1, p.clip.frames); ++i) {
                char n[16];
                std::snprintf(n, sizeof n, "/%03d.png", i);
                const bool ok = fs::exists(dir / (strip(p.clip.file) + n));
                if (!ok) std::printf("  page %s: clip frame %s%s is missing\n", p.id.c_str(), p.clip.file.c_str(), n);
                CHECK(ok);
                if (!ok) break;
            }
        }
    }
    for (const char* sub : {"pics", "clips"})
        if (fs::exists(dir / sub))
            for (const auto& e : fs::directory_iterator(dir / sub)) {
                std::string rel = std::string(sub) + "/" + e.path().filename().string();
                if (!used.count(rel)) std::printf("  %s is on no Manual page: use it or delete it\n", rel.c_str());
                CHECK(used.count(rel) == 1);
            }
    auto shots = nlohmann::json::parse(file_text(dir / "shots.json"), nullptr, false);
    if (shots.is_object() && shots.contains("shots"))
        for (const auto& s : shots["shots"]) {
            const std::string id = s.value("id", "");
            const bool ok = used.count("pics/" + id + ".png") || used.count("clips/" + id);
            if (!ok) std::printf("  shots.json shot %s is on no Manual page: use it or take it out\n", id.c_str());
            CHECK(ok);
        }
    // tooltips: each button id still appears in the game's code or screen files
    std::string code;
    for (const fs::path& d : {gh::u8path(GH_SOURCE_DIR) / "src", gh::u8path(GH_SOURCE_DIR) / "data"})
        for (const auto& e : fs::recursive_directory_iterator(d)) {
            const auto ext = e.path().extension();
            if (e.path().filename() == "tooltips.json") continue;
            if (ext == ".cpp" || ext == ".h" || (ext == ".json" && e.file_size() < 2000000)) code += file_text(e.path());
        }
    gh::Tooltips t;
    CHECK(t.load(nlohmann::json::parse(file_text(dir / "tooltips.json"), nullptr, false)));
    for (const auto& [screen, list] : t.all())
        for (const auto& [id, tip] : list) {
            const bool there = code.find("\"" + id + "\"") != std::string::npos;
            if (!there) std::printf("  tooltip %s/%s: no button with that id in the game any more\n", screen.c_str(), id.c_str());
            CHECK(there);
        }
}

TEST(manual_glossary_part_pictures) {  // L2: a turning picture strip per Parts Glossary part (tools/manual_parts.py)
    CHECK(gh::glossary_slug("Fuel Pump (Mech.)") == "fuel_pump_mech");
    CHECK(gh::glossary_slug("302 V8 block") == "302_v8_block");
    CHECK(gh::glossary_slug("--") == "part");
    gh::ManualEntry e{"manual/parts/x.png", "X", {"line"}};
    CHECK(e.face_frames == 0);  // older rows (the Customer Book faces) stay still pictures
    namespace fs = std::filesystem;
    const fs::path dir = gh::u8path(GH_SOURCE_DIR) / "data" / "manual" / "parts";
    int n = 0;
    if (fs::exists(dir))
        for (const auto& f : fs::directory_iterator(dir)) {
            const std::string b = file_text(f.path());
            CHECK(f.path().extension() == ".png" && b.size() > 24 && b.compare(1, 3, "PNG") == 0);
            if (b.size() <= 24) continue;
            auto be = [&](size_t at) { return (uint32_t(uint8_t(b[at])) << 24) | (uint32_t(uint8_t(b[at + 1])) << 16) | (uint32_t(uint8_t(b[at + 2])) << 8) | uint8_t(b[at + 3]); };
            const uint32_t w = be(16), h = be(20);
            const bool strip = h > 0 && w == h * uint32_t(gh::kGlossaryFrames);
            if (!strip) std::printf("  %s is %ux%u, not a strip of %d square frames\n", f.path().filename().string().c_str(), w, h, gh::kGlossaryFrames);
            CHECK(strip);
            ++n;
        }
    CHECK(n > 100);
}

TEST(manual_long_contents_run_over_spreads) {  // a tab with more pages than one contents spread holds
    nlohmann::json j = {{"tabs", {{{"id", "a"}, {"label", "A"}, {"sections", {"S", "T"}}}, {{"id", "b"}, {"label", "B"}, {"sections", {"U"}}}}}, {"pages", nlohmann::json::array()}};
    for (int i = 0; i < 70; ++i)
        j["pages"].push_back({{"id", "p" + std::to_string(i)}, {"tab", "a"}, {"section", i < 40 ? "S" : "T"}, {"title", "Page " + std::to_string(i)}, {"basics", {"x"}}});
    j["pages"].push_back({{"id", "q"}, {"tab", "b"}, {"section", "U"}, {"title", "Q"}, {"basics", {"x"}}});
    gh::Manual m;
    std::string why;
    CHECK(m.load(j, &why));
    m.open("nowhere");
    manual_click(m, "tab:a");
    auto rows_shown = [&] { std::vector<std::string> v; for (const auto& s : m.spots()) if (s.id.rfind("page:", 0) == 0) v.push_back(s.id); return v; };
    auto first = rows_shown();
    CHECK(!first.empty() && first.size() < 70 && first.front() == "page:p0");
    manual_click(m, "next");  // the rest of the contents, not the first page
    auto second = rows_shown();
    CHECK(m.page_id().empty() && !second.empty() && second.front() == "page:p" + std::to_string(first.size()));
    size_t seen = first.size() + second.size();
    while (seen < 70) { manual_click(m, "next"); auto r = rows_shown(); CHECK(!r.empty() && m.page_id().empty()); if (r.empty()) break; seen += r.size(); }
    CHECK(seen == 70);
    manual_click(m, "next");
    CHECK(m.page_id() == "p0");  // then the pages
    manual_click(m, "prev");
    CHECK(m.page_id().empty());
    manual_click(m, "tab:b");  // another list starts at its top
    manual_click(m, "tab:a");
    CHECK(rows_shown().front() == "page:p0");
    manual_click(m, "next");
    manual_click(m, "prev");
    CHECK(rows_shown().front() == "page:p0");
}
