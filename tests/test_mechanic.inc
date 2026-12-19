#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>

#include "dialog.h"
#include "mechanic.h"
#include "signin.h"

TEST(mechanic_skill_advance) {
    gh::Mechanic m;
    CHECK(m.cash == 5000.0f && m.skill == 0);
    CHECK(!m.check_skill_advance());
    for (int j = 0; j < 9; ++j) m.set_job_done(j * 7);
    CHECK(m.completed_job_count() == 9 && m.job_done(14) && !m.job_done(15));
    auto msg = m.check_skill_advance();
    CHECK(msg && m.skill == 1);
    CHECK(msg && msg->find("from Learning skill to the Novice skill level") != std::string::npos);
    // One step at a time: lots of cash from Novice goes to Handy, then Expert, then Mekada in one check.
    m.cash = 200000;
    msg = m.check_skill_advance();
    CHECK(m.skill == 4);
    CHECK(msg && msg->find("more cars in the Auction") != std::string::npos);
    // Never past Mekada, and no message when nothing changes.
    CHECK(!m.check_skill_advance() && m.skill == 4);
    // Cash just under the line does nothing.
    gh::Mechanic n;
    n.cash = 14999.99f;
    CHECK(!n.check_skill_advance());
    n.cars.resize(5);  // more than 4 cars needs Novice first (one step from Learning)
    CHECK(!n.check_skill_advance() && n.skill == 0);
}

TEST(mechanic_json_round_trip) {
    gh::Mechanic m;
    m.slot = 3;
    m.name = "Fett";
    m.skill = 2;
    m.cash = 1234.5f;
    m.work_time = 3725;
    m.set_job_done(40);
    gh::OwnedCar c;
    c.car_id = 4;
    c.in_workshop = true;
    c.paint = 7;
    c.parts.push_back({1, 4, 2, 0.05f, false});
    m.cars.push_back(c);
    m.bank(4).bin.push_back({106, 4, 1, -0.02f, true});
    auto back = gh::Mechanic::from_json(nlohmann::json::parse(m.to_json().dump()));
    CHECK(back.has_value());
    if (!back) return;
    CHECK(back->slot == 3 && back->name == "Fett" && back->skill == 2 && back->cash == 1234.5f);
    CHECK(back->job_done(40) && back->completed_job_count() == 1);
    CHECK(back->cars.size() == 1 && back->workshop_car() && back->workshop_car()->paint == 7);
    CHECK(back->cars[0].parts.size() == 1 && !back->cars[0].parts[0].bolted && back->cars[0].parts[0].condition == 2);
    CHECK(back->banks.size() == 1 && back->banks[0].bin.size() == 1 && back->banks[0].bin[0].id == 106);
    // Junk is refused, odd values are clamped.
    CHECK(!gh::Mechanic::from_json(nlohmann::json::parse("[1,2]")));
    auto odd = gh::Mechanic::from_json(nlohmann::json{{"name", "X"}, {"skill", 99}, {"slot", -4}});
    CHECK(odd && odd->skill == 4 && odd->slot == 0);
}

TEST(mechanic_reads_original_save) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    if (!full_pack(p)) return;
    auto tree = p.load_json("mechanics/0.mek.json");
    CHECK(tree.has_value());
    if (!tree) return;
    auto m = gh::Mechanic::from_tagged(*tree);
    CHECK(m.has_value());
    if (!m) return;
    CHECK(m->name == "Chemical" && m->skill == 1 && std::fabs(m->cash - 3674.99f) < 0.01f);
    CHECK(m->work_time == 1341 && m->career_cars == 2);
    CHECK(m->banks.size() == 4 && m->banks[0].car_id == 4 && m->banks[0].bin.size() == 3);
    CHECK(m->cars.size() == 1 && m->cars[0].car_id == 5219 && m->cars[0].purchase_cost == 1680.0f);
    CHECK(m->workshop_car() != nullptr);
    CHECK(gh::format_time(m->work_time) == "00:22:21");
}

TEST(mechanic_formats) {
    CHECK(gh::format_time(0) == "00:00:00");
    CHECK(gh::format_time(3725) == "01:02:05");
    CHECK(gh::format_cash(5000) == "$5,000.00");
    CHECK(gh::format_cash(3674.989f) == "$3,674.99");
    CHECK(gh::format_cash(1234567.5f) == "$1,234,567.50");
    CHECK(gh::format_cash(-12.5f) == "-$12.50");
    CHECK(gh::clean_mechanic_name("Fett <script>\x01!") == "Fett script!");
    CHECK(gh::clean_mechanic_name(std::string(40, 'a')).size() == 20);
}

TEST(mechanic_roster_files) {
    auto dir = std::filesystem::temp_directory_path() / "gh_roster_test";
    std::filesystem::remove_all(dir);
    gh::Roster r(dir);
    r.load();
    CHECK(!r.at(0) && !r.at(9));
    gh::Mechanic* m = r.create(2, "Fett");
    CHECK(m && m->slot == 2 && m->cash == 5000.0f);
    CHECK(!r.create(2, "Again"));   // slot taken
    CHECK(!r.create(3, "\x01\x02")); // no usable name
    CHECK(std::filesystem::exists(r.file(2)));
    m->cash = 42;
    CHECK(r.save(*m));
    gh::Roster again(dir);
    again.load();
    CHECK(again.at(2) && again.at(2)->name == "Fett" && again.at(2)->cash == 42.0f);
    // A broken save is skipped, not fatal.
    { std::ofstream(again.file(5)) << "{not json"; }
    again.load();
    CHECK(!again.at(5) && again.at(2));
    {  // a deleted mechanic's car paint goes with it (the next one in the row started with that paint on car 1)
        std::filesystem::create_directories(dir / "paint");
        for (const char* f : {"2-1.png", "2-1.png.finish.png", "2-job.png", "12-1.png", "3-1.png"}) std::ofstream(dir / "paint" / f) << "x";
    }
    again.remove(2);
    CHECK(!std::filesystem::exists(dir / "paint" / "2-1.png") && !std::filesystem::exists(dir / "paint" / "2-1.png.finish.png") &&
          !std::filesystem::exists(dir / "paint" / "2-job.png"));
    CHECK(std::filesystem::exists(dir / "paint" / "12-1.png") && std::filesystem::exists(dir / "paint" / "3-1.png"));
    CHECK(!again.at(2) && !std::filesystem::exists(again.file(2)));
    std::filesystem::remove_all(dir);
}

TEST(signin_new_and_delete) {
    auto dir = std::filesystem::temp_directory_path() / "gh_signin_test";
    std::filesystem::remove_all(dir);
    gh::Roster roster(dir);
    roster.load();
    gh::SignIn s(roster);
    gh::Ui ui;
    if (!load_ui(ui)) { CHECK(false); return; }
    s.update_buttons(ui);
    CHECK(!ui.find("new_mechanic_4")->disabled && ui.find("delete_mechanic_4")->disabled);
    gh::Dialog dlg;
    CHECK(s.act("new_mechanic:4", dlg) && dlg.open() && dlg.purpose() == "new:4");
    CHECK(dlg.key(SDLK_RETURN).empty() && dlg.open());  // nothing typed yet
    dlg.type("Fett");
    dlg.key(SDLK_BACKSPACE);
    dlg.type("t2");
    CHECK(dlg.typed() == "Fett2");
    std::string b = dlg.key(SDLK_RETURN);
    CHECK(b == "ok" && !dlg.open());
    CHECK(s.answer(dlg, b) == 4);
    s.update_buttons(ui);
    CHECK(ui.find("new_mechanic_4")->disabled && !ui.find("delete_mechanic_4")->disabled);
    auto c = s.cells(4);
    CHECK(c && c->name == "Fett2" && c->skill == "Learning" && c->cash == "$5,000.00" && c->cars == "0");
    CHECK(s.row_at(200, 162 + 4 * 24 + 5) == 4);
    CHECK(s.row_at(200, 162 + 3 * 24 + 5) == -1);  // empty row
    CHECK(s.row_at(50, 162 + 4 * 24 + 5) == -1);   // the button column
    // Delete asks first; Cancel keeps the mechanic, OK removes it.
    CHECK(s.act("delete_mechanic:4", dlg) && dlg.open());
    CHECK(dlg.key(SDLK_ESCAPE) == "cancel");
    CHECK(s.answer(dlg, "cancel") == -1 && roster.at(4));
    s.act("delete_mechanic:4", dlg);
    const auto& ok = dlg.buttons().front();
    dlg.mouse_down(ok.rect.x + 3, ok.rect.y + 3);
    CHECK(dlg.mouse_up(ok.rect.x + 3, ok.rect.y + 3) == "ok");
    s.answer(dlg, "ok");
    CHECK(!roster.at(4));
    CHECK(!s.act("goto:credits", dlg));
    std::filesystem::remove_all(dir);
}

TEST(fonts_all_load) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::Fonts f;
    CHECK(f.load(p));
    CHECK(f.signin.width("abc") == f.signin.width("ABC"));  // lower case uses the capitals
    CHECK(f.dialog.width("\"") > 2);                        // the two-part quote glyph is one character
    CHECK(f.cash.width("$5000.00") > 0);
    auto lines = gh::Fonts::wrap(f.dialog, "Are you sure you want to delete this mechanic forever?", 120);
    CHECK(lines.size() >= 2);
    for (const auto& l : lines) CHECK(f.dialog.width(l) <= 120);
    CHECK(gh::Fonts::wrap(f.dialog, "a\nb", 500).size() == 2);
}

TEST(car_index) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::load_kind_profiles(p);  // as the game does: ATVs and karts read as their own types
    auto cars = gh::list_cars(p);
    CHECK(std::count_if(cars.begin(), cars.end(), [](const gh::CarInfo& c) { return gh::original_vehicle(c) || c.id == gh::kSantaCarId; }) == 14);  // the 13 originals + the Sleigh, not the 2000s cars, rigs or off-road
    gh::reset_kind_profiles();
    const gh::CarInfo* mustang = gh::find_car(cars, 4);
    CHECK(mustang && mustang->folder == "Mustang");
    std::set<int> ids;
    for (const auto& c : cars) ids.insert(c.id);
    CHECK(ids.size() == cars.size());
    gh::CarDef d;
    std::string err;
    CHECK(gh::load_cardef(p, "F350", d, err) && d.id == 60 && d.min_skill == 3);
}

TEST(time_in_words_like_the_original) {
    CHECK(gh::format_time_words(0) == "0 second");
    CHECK(gh::format_time_words(59) == "59 seconds");
    CHECK(gh::format_time_words(61) == "1 minute and 1 second");
    CHECK(gh::format_time_words(2 * 3600 + 5 * 60 + 9) == "2 hours and 5 minutes and 9 seconds");
    CHECK(gh::format_time_words(3600 + 2) == "1 hour and 2 seconds");
}

// A player folder whose name isn't plain ASCII (accents, a non-Latin user name) must work the same; on Windows
// std::filesystem would read a plain std::string in the system code page, so the game goes through gh::u8path.
TEST(non_ascii_folder_names) {
    const std::string base = gh::u8str(std::filesystem::temp_directory_path()) + "/gh_u8_test_Jos\xC3\xA9_\xD0\x96";
    std::filesystem::remove_all(gh::u8path(base));
    const std::string user = gh::find_userdir(base + "/userdata");
    CHECK(user == base + "/userdata");
    CHECK(std::filesystem::is_directory(gh::u8path(user)));
    gh::Settings s;
    s.width = 1024;
    CHECK(s.save(user + "/settings.ini"));
    gh::Settings back;
    CHECK(back.load(user + "/settings.ini"));
    CHECK(back.width == 1024);
    {
        gh::Roster r(gh::u8path(user) / "mechanics");
        CHECK(r.create(0, "Rene") != nullptr);
    }
    gh::Roster again(gh::u8path(user) / "mechanics");
    again.load();
    CHECK(again.at(0).has_value() && again.at(0)->name == "Rene");
    const std::string shot_dir = user + "/SnapShots/Ren\xC3\xA9";
    std::filesystem::create_directories(gh::u8path(shot_dir));
    CHECK(gh::u8path(gh::free_snapshot_name(shot_dir)) == gh::u8path(shot_dir) / "000.png");
    CHECK(gh::start_log_file(user + "/gearhead.log"));
    gh::stop_log_file();
    CHECK(std::filesystem::is_regular_file(gh::u8path(user + "/gearhead.log")));
    std::filesystem::remove_all(gh::u8path(base));
}

TEST(car_keeps_its_workshop_view) {
    gh::Mechanic m;
    m.name = "View";
    gh::OwnedCar a, b;
    a.car_id = 1; a.in_workshop = true;
    a.view_yaw = 2.5f; a.view_pitch = 0.9f; a.view_dist = 321.0f; a.view_tab = 2;
    b.car_id = 2;  // never looked at: no view saved
    m.cars = {a, b};
    auto j = m.to_json();
    CHECK(j["cars"][0].contains("view") && !j["cars"][1].contains("view"));
    auto back = gh::Mechanic::from_json(nlohmann::json::parse(j.dump()));
    CHECK(back && back->cars.size() == 2);
    if (!back || back->cars.size() != 2) return;
    const auto& c = back->cars[0];
    CHECK(c.view_yaw == 2.5f && c.view_pitch == 0.9f && c.view_dist == 321.0f && c.view_tab == 2);
    CHECK(back->cars[1].view_dist == 0 && back->cars[1].view_tab == 0);
    j["cars"][0]["view"] = {1, 1, -5, 9};  // a hand-edited bad view is ignored
    auto bad = gh::Mechanic::from_json(j);
    CHECK(bad && bad->cars[0].view_dist == 0);
    j["cars"][0]["view"] = {1, 1, 50, 9};  // a bad tab is clamped
    auto clamped = gh::Mechanic::from_json(j);
    CHECK(clamped && clamped->cars[0].view_tab == 3);
}

// RESTART's money (Fett, Dec 17): Classic plays like 1999 (cash back to what it was when the job began);
// Overhauled gives back only the job's own spending, so other money since stays.
TEST(mechanic_restart_cash_classic_1999_rule_overhauled_job_only) {
    gh::Mechanic c;
    c.job_start_cash = 5000;
    c.cash = 3200;  // $800 on the job, $1,000 on something else
    c.job_spent = 800;
    gh::restart_job_cash(c, false);
    CHECK(c.cash == 5000 && c.job_spent == 0 && c.job_start_cash == 5000);
    gh::Mechanic o = c;
    o.cash = 3200;
    o.job_spent = 800;
    gh::restart_job_cash(o, true);
    CHECK(o.cash == 4000 && o.job_spent == 0 && o.job_start_cash == 4000);
}
