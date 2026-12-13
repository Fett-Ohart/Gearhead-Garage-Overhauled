// The "Shafted by Santa" secret (src/naughty.h): when Santa takes the Sleigh, the apology, the secret parts.

#include <cstdio>
#include <fstream>
#include <set>

#include "achievements.h"
#include "autocar.h"
#include "cardef.h"
#include "jobgen.h"
#include "mechanic.h"
#include "naughty.h"
#include "paint.h"
#include "settings.h"

TEST(naughty_santa_takes_it_only_on_a_december_night) {
    gh::Mechanic m;
    const float hit = 0.0f, miss = 0.5f;
    CHECK(gh::naughty::takes_it(m, gh::kSantaCarId, 12, 2, hit));
    CHECK(gh::naughty::takes_it(m, gh::kSantaCarId, 12, 0, hit));
    CHECK(!gh::naughty::takes_it(m, gh::kSantaCarId, 12, 4, hit));   // morning: too light out
    CHECK(!gh::naughty::takes_it(m, gh::kSantaCarId, 12, 23, hit));
    CHECK(!gh::naughty::takes_it(m, gh::kSantaCarId, 11, 2, hit));   // not December
    CHECK(!gh::naughty::takes_it(m, gh::kSantaCarId, 12, 2, miss));  // very rare
    CHECK(!gh::naughty::takes_it(m, 1, 12, 2, hit));                 // only the Sleigh
    gh::Mechanic sb;
    sb.sandbox = true;
    CHECK(!gh::naughty::takes_it(sb, gh::kSantaCarId, 12, 2, hit));
    gh::naughty::mark_taken(m);
    CHECK(!gh::naughty::takes_it(m, gh::kSantaCarId, 12, 2, hit));   // once per mechanic
    gh::award_badges(m, {}, "2026-12-13");
    gh::award_badges(sb, {}, "2026-12-13");
    CHECK(gh::badge_earned(m, "shafted_by_santa"));
    CHECK(!gh::badge_earned(sb, "shafted_by_santa"));
    // the apology comes a few jobs later, once
    CHECK(!gh::naughty::sorry_due(m));
    m.random_done += gh::naughty::kJobsUntilSorry - 1;
    CHECK(!gh::naughty::sorry_due(m));
    m.random_done += 1;
    CHECK(gh::naughty::sorry_due(m));
    gh::naughty::mark_sorry(m);
    CHECK(!gh::naughty::sorry_due(m));
    CHECK(!gh::naughty::sorry_due(sb));
}

TEST(naughty_notes_and_the_secret_for_good) {
    std::set<std::string> tabs, sorry;
    for (float f : {0.0f, 0.4f, 0.8f, 0.999f, 1.0f}) { tabs.insert(gh::naughty::tab_note(f)); sorry.insert(gh::naughty::sorry_note(f)); }
    CHECK(tabs.size() == 3 && sorry.size() == 3);
    for (const auto& t : tabs) CHECK(t.find("tab") != std::string::npos && t.back() == '.');
    for (const auto& t : sorry) CHECK(t.find("Mrs. Claus") != std::string::npos);
    // the secret is kept in the settings file, for every mechanic on this computer
    gh::Settings s;
    CHECK(!gh::naughty::open(s));
    gh::naughty::open_for_good(s);
    gh::naughty::open_for_good(s);
    CHECK(gh::naughty::open(s) && s.secrets.size() == 1);
    const gh::Settings back = gh::Settings::parse(s.to_text());
    CHECK(gh::naughty::open(back) && back.secrets.size() == 1);
    CHECK(!gh::naughty::open(gh::Settings::parse(gh::Settings{}.to_text())));
    gh::Mechanic m;
    CHECK(gh::naughty::grant(m));
    CHECK(!gh::naughty::grant(m));  // nothing twice
    CHECK(std::count(m.unlocks.begin(), m.unlocks.end(), std::string(gh::naughty::kDecalUnlock)) == 1);
    for (const auto& p : gh::naughty::paints()) CHECK(gh::extra_paint_index(p) >= int(gh::kChartColors));
    CHECK(gh::extra_paint_index(gh::naughty::krampus_paint()) >= 0);
}

TEST(naughty_parts_in_the_shipped_sleigh_kit) {  // the source kit (data/parts) has every naughty part
    std::ifstream in(gh::u8path(GH_SOURCE_DIR) / "data" / "parts" / "cars" / "santa" / "parts.json", std::ios::binary);
    const auto kit = nlohmann::json::parse(in, nullptr, false);
    CHECK(kit.is_object() && kit.contains("parts"));
    std::set<int> ids;
    if (kit.is_object() && kit.contains("parts"))
        for (const auto& part : kit["parts"])
            for (const auto& f : part.value("record", nlohmann::json::array()))
                if (f.value("tag", 0) == 300 && f["value"].is_number_integer()) ids.insert(f["value"].get<int>());
    for (int id : gh::naughty::part_ids()) CHECK(ids.count(id) == 1);
}

TEST(naughty_parts_hidden_until_open_and_the_krampus_sleigh) {
    gh::AssetPack p;
    if (!p.open(assets_dir()) || !p.exists("parts/cars/santa/parts.json")) return;
    const bool was_kit = gh::parts_kit();
    gh::set_parts_kit(true);
    std::string err;
    gh::CarDef open_def, hidden_def;
    gh::set_hidden_kit_parts("santa", {});
    CHECK(gh::load_cardef(p, "santa", open_def, err));
    if (!open_def.part(gh::naughty::part_ids().front())) {  // a pack built before the naughty parts: rebuild it to test these
        std::printf("  (skipped: this pack's Sleigh kit has no naughty parts yet)\n");
        gh::set_parts_kit(was_kit);
        return;
    }
    for (int id : gh::naughty::part_ids()) CHECK(open_def.part(id) != nullptr);
    gh::set_hidden_kit_parts("santa", gh::naughty::part_ids());
    CHECK(gh::load_cardef(p, "santa", hidden_def, err));
    for (int id : gh::naughty::part_ids()) CHECK(hidden_def.part(id) == nullptr);
    CHECK(hidden_def.part(191) != nullptr && hidden_def.part(1001) != nullptr);  // the stock Sleigh parts stay
    {   // their meshes are never drawn while hidden
        gh::Auto h(hidden_def);
        h.fill_stock(3);
        const auto nodes = h.hidden_nodes();
        for (int id : gh::naughty::part_ids())
            if (const gh::PartDef* d = open_def.part(id); d && !d->mesh.empty())
                CHECK(std::find(nodes.begin(), nodes.end(), d->mesh) != nodes.end());
    }
    for (const auto& d : hidden_def.parts) {  // nothing points at a hidden part
        for (int id : gh::naughty::part_ids()) {
            CHECK(std::find(d.remove_dep.begin(), d.remove_dep.end(), id) == d.remove_dep.end());
            CHECK(std::find(d.attach_dep.begin(), d.attach_dep.end(), id) == d.attach_dep.end());
        }
    }
    gh::set_hidden_kit_parts("santa", {});
    // the Krampus Sleigh: Krampus parts on, the skis and stock lanterns off, nothing clashing
    gh::Auto a(open_def);
    a.fill_stock(2);
    CHECK(gh::naughty::make_krampus(a) == int(gh::naughty::krampus_fit().size()));
    for (int id : gh::naughty::krampus_fit()) CHECK(a.is_fitted(id) && a.find(id)->condition == 3);
    for (int id : gh::naughty::krampus_remove()) CHECK(!a.is_fitted(id));
    for (const auto& f : a.fitted()) {
        const gh::PartDef* d = open_def.part(f.id);
        CHECK(d != nullptr);
        if (!d || !d->mutex) continue;
        for (const auto& g : a.fitted())
            if (g.id != f.id) if (const gh::PartDef* o = open_def.part(g.id)) CHECK((o->mutex & d->mutex) == 0);
    }
    gh::set_parts_kit(was_kit);
}
