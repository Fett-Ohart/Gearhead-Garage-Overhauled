// Vehicle pass (Fett, Dec 14): every shipped vehicle loads with its parts and bolts, comes up where it should (random
// jobs, auctions, the JunkYard / Truck Yard) unless only a story hands it out, has its own performance line, prices,
// StoreRoom sizes, and customer words that fit its type. A vehicle that would never show up fails here.
#include <regex>
#include <set>

#include "cardef.h"
#include "career.h"
#include "hitch.h"
#include "jobgen.h"
#include "mechanic.h"
#include "rarefinds.h"
#include "storeroom.h"
#include "upgrades.h"
#include "yardstock.h"

TEST(every_vehicle_loads_and_comes_up_where_it_should) {
    auto lower = [](std::string s) { for (auto& ch : s) ch = char(std::tolower(static_cast<unsigned char>(ch))); return s; };
    gh::AssetPack pack;
    if (!pack.open(assets_dir())) { CHECK(false); return; }
    const auto cars = gh::list_cars(pack);
    if (cars.size() < 100) { std::puts("  skip: pack without the shipped vehicles"); return; }

    // the story's own vehicles (a customer's car, a reward)
    std::vector<gh::Job> story;
    std::string err;
    CHECK(gh::load_story(pack, cars, story, err));
    std::set<int> story_ids;
    std::set<std::string> rewards;
    for (const auto& j : story) {
        story_ids.insert(j.car_id);
        if (!j.reward_vehicle.empty()) rewards.insert(lower(j.reward_vehicle));
    }
    for (const auto& f : gh::rarefinds::finds()) {  // the rare vehicles: a visit, an offer or a barn find hands them out
        rewards.insert(lower(f.folder));
        if (f.gives && *f.gives) rewards.insert(lower(f.gives));
    }

    // a mechanic who has opened everything a vehicle can wait for
    gh::Mechanic m;
    m.sandbox = true;
    for (const auto& c : cars)
        if (!c.unlock.empty() && c.unlock != "secret") m.unlocks.push_back(c.unlock);
    const auto& goals = gh::vehicle_unlock_goals();

    auto perf = pack.load_json("perf/vehicles.json");
    CHECK(perf && perf->contains("vehicles"));
    gh::CommentBook book;
    CHECK(gh::load_comments(pack, book));

    uint32_t seed = 4242;
    const gh::yardstock::Rnd rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / float(1u << 24); };
    const std::regex car_word("(^|[^A-Za-z'])[Cc]ar([^A-Za-z']|$)");
    std::set<std::string> kinds;
    int checked = 0;
    for (const auto& ci : cars) {
        const std::string what = "  " + ci.folder + " (" + ci.kind_id + "): ";
        kinds.insert(gh::kind_key(ci));
        gh::CarDef def;
        if (!gh::load_cardef(pack, ci.folder, def, err)) { std::printf("%swon't load: %s\n", what.c_str(), err.c_str()); CHECK(false); continue; }
        gh::apply_parts_kit(pack, ci.folder, def);  // Enhanced: the parts kit (the originals' upgrades live there)
        ++checked;

        // parts, bolts, prices, StoreRoom sizes
        int stock = 0, ups = 0;
        for (const auto& p : def.parts) {
            (p.custom ? ups : stock)++;
            if (p.cost_max <= 0) { std::printf("%s%s has no price\n", what.c_str(), p.name.c_str()); CHECK(false); }
            const int q = gh::storeroom::size_q(p);
            if (q < 1 || q > 12) { std::printf("%s%s StoreRoom size %d\n", what.c_str(), p.name.c_str(), q); CHECK(false); }
        }
        if (stock < 10 || ups < 3) { std::printf("%s%d stock parts, %d upgrades\n", what.c_str(), stock, ups); CHECK(false); }

        // where it comes up: secret ones only from the story, the rest open once their goal is met and in some month
        if (ci.unlock == "secret") {
            if (!story_ids.count(ci.id) && !rewards.count(lower(ci.folder))) { std::printf("%ssecret but no story or rare find hands it out\n", what.c_str()); CHECK(false); }
        } else {
            const bool known = ci.unlock.empty() || ci.unlock == "rigs" || std::find(goals.begin(), goals.end(), ci.unlock) != goals.end();
            if (!known) { std::printf("%sunknown unlock %s\n", what.c_str(), ci.unlock.c_str()); CHECK(false); }
            if (!gh::vehicle_open(ci, m)) { std::printf("%snever opens\n", what.c_str()); CHECK(false); }
            bool season = false;
            for (int mo = 1; mo <= 12; ++mo) season = season || gh::vehicle_in_season(ci, mo);
            if (!season) { std::printf("%sin season in no month\n", what.c_str()); CHECK(false); }
            if (ci.min_skill > 4) { std::printf("%smin skill %d past the top rank\n", what.c_str(), ci.min_skill); CHECK(false); }
            if (ci.often <= 0) { std::printf("%soften 0 (never picked)\n", what.c_str()); CHECK(false); }
        }

        // the lot or the Truck Yard
        CHECK(gh::is_yard_vehicle(ci) == (ci.kind_id == "rig" || ci.kind_id == "semi_trailer"));

        // a JunkYard wreck of it has parts (kPartOdds of each stock part: 20 tries can't all come up empty)
        bool parts = false;
        for (int t = 0; t < 20 && !parts; ++t) parts = !gh::yardstock::make_wreck(def, rnd).parts.empty();
        if (!parts) { std::printf("%sJunkYard wrecks come up empty\n", what.c_str()); CHECK(false); }

        // its own performance line
        if (perf && perf->contains("vehicles") && !(*perf)["vehicles"].contains(ci.folder) && !(*perf)["vehicles"].contains(lower(ci.folder))) {
            std::printf("%sno performance line\n", what.c_str());
            CHECK(false);
        }

        // a random customer job for it, with words for its type
        bool made = false;
        for (int t = 0; t < 6; ++t) {
            gh::JobTuning tune;
            tune.text = true;
            auto job = gh::make_random_job(book, def, rnd, tune);
            if (!job) continue;
            made = true;
            if (ci.kind_id == "car" || ci.kind_id == "bike") continue;  // bikes get bike_words where the job is offered
            for (const auto& ph : job->phases)
                if (std::regex_search(ph.text, car_word)) { std::printf("%scustomer says car: %s\n", what.c_str(), ph.text.c_str()); CHECK(false); break; }
        }
        if (!made) { std::printf("%sno random job\n", what.c_str()); CHECK(false); }
    }
    CHECK(checked == int(cars.size()));

    // every type with a share turns up in random jobs, and every vehicle that may come up does, month by month
    std::set<int> picked;
    std::set<std::string> picked_kinds;
    for (int mo = 1; mo <= 12; ++mo) {
        gh::set_pick_month(mo);
        auto pool = gh::random_job_pool(cars, 4, true, mo == 12);
        pool.erase(std::remove_if(pool.begin(), pool.end(), [&](const gh::CarInfo* c) { return !gh::vehicle_open(*c, m) || !gh::vehicle_in_season(*c, mo); }), pool.end());
        for (int a = 0; a < 200; ++a)
            for (int b = 0; b < 200; ++b)
                if (const gh::CarInfo* c = gh::pick_vehicle(pool, (a + 0.5f) / 200, (b + 0.5f) / 200)) { picked.insert(c->id); picked_kinds.insert(gh::kind_key(*c)); }
    }
    gh::set_pick_month(0);
    for (const auto& k : kinds)
        if (!picked_kinds.count(k)) { std::printf("  type %s never comes up in random jobs\n", k.c_str()); CHECK(false); }
    for (const auto& ci : cars)
        if (ci.unlock != "secret" && !picked.count(ci.id)) { std::printf("  %s (%s) never comes up in random jobs\n", ci.folder.c_str(), ci.kind_id.c_str()); CHECK(false); }

    // the auction can put every one of them on the block
    const auto auction = gh::auction_pool(cars, 4, true);
    for (const auto& ci : cars)
        if (ci.unlock != "secret" && std::none_of(auction.begin(), auction.end(), [&](const gh::CarInfo* c) { return c->id == ci.id; })) {
            std::printf("  %s missing from the auction pool\n", ci.folder.c_str());
            CHECK(false);
        }
}
