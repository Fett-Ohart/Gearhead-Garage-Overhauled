// Original mode audit (gap check L4): with the master switch on Original, none of the rebuild's added content
// may come up: only the original game's vehicles in jobs and auctions, no added stickers or kit parts, one bay,
// the original lot size, and the story stops after the original jobs.
#include "shopbays.h"

TEST(original_mode_shows_nothing_new) {
    gh::AssetPack pack;
    if (!pack.open(GH_DEFAULT_ASSETS)) { std::puts("skip: no assets"); return; }
    gh::load_kind_profiles(pack);  // as the game does first: quads, karts and the rest are their own types
    const auto cars = gh::list_cars(pack);
    // the original game's own vehicles: the 10 on the disc, Doom Buggy, Indycar and the '77 pickup (Santa's Sleigh,
    // id 1225, is the Santa update's and is checked by id)
    int originals = 0;
    for (const auto& c : cars) {
        if (!gh::original_vehicle(c)) continue;
        ++originals;
        CHECK(!gh::enhanced_only(c));
    }
    if (originals != 13) {
        std::printf("  original vehicles: %d (want 13):", originals);
        for (const auto& c : cars) if (gh::original_vehicle(c)) std::printf(" %s(%d)", c.folder.c_str(), c.id);
        std::printf("\n");
    }
    CHECK(originals == 13);
    for (int skill = 0; skill <= 4; ++skill)
        for (bool december : {false, true}) {
            for (const gh::CarInfo* c : gh::random_job_pool(cars, skill, false, december)) {
                const bool ok = gh::original_vehicle(*c) || c->id == gh::kSantaCarId;
                if (!ok) std::printf("  Original random job could bring %s\n", c->folder.c_str());
                CHECK(ok);
            }
        }
    for (int skill = 0; skill <= 4; ++skill)
        for (const gh::CarInfo* c : gh::auction_pool(cars, skill, false)) {
            const bool ok = gh::original_vehicle(*c) || c->id == gh::kSantaCarId;
            if (!ok) std::printf("  Original auction could show %s\n", c->folder.c_str());
            CHECK(ok);
        }
    // stickers: only the original game's
    const auto decals = gh::load_decals(pack);
    std::vector<std::string> every_unlock;
    for (const auto& d : decals) if (!d.unlock.empty()) every_unlock.push_back(d.unlock);
    for (const auto& d : gh::decals_on_sale(decals, every_unlock, false)) {
        if (d.added) std::printf("  Original catalog sells added sticker %s\n", d.name.c_str());
        CHECK(!d.added);
    }
    // parts: with the kit switched off (as Original does), no kit parts on any original vehicle
    const bool kit_was = gh::parts_kit();
    gh::set_parts_kit(false);
    for (const auto& c : cars) {
        if (!gh::original_vehicle(c)) continue;
        gh::CarDef def;
        std::string err;
        if (!gh::load_cardef(pack, c.folder, def, err)) { std::printf("  %s: %s\n", c.folder.c_str(), err.c_str()); CHECK(false); continue; }
        int kit = 0;
        for (const auto& p : def.parts) if (gh::kit_part_id(p.id)) ++kit;
        if (kit) std::printf("  Original %s has %d kit parts\n", c.folder.c_str(), kit);
        CHECK(kit == 0);
    }
    gh::set_parts_kit(kit_was);
    // shop: one bay and the original lot, whatever the save holds
    gh::Mechanic m;
    m.bays = 3;
    m.lot_spaces = 8;
    CHECK(gh::bays::count(m, false) == 1);
    CHECK(!gh::bays::other_bay_free(m, false));
    CHECK(m.lot_size(false) == gh::Mechanic::kLotSize);
    // story: with every job below 100 done, Original has nothing more to give
    std::vector<gh::Job> jobs = gh::load_jobs(pack);  // as the game loads them: the original jobs, then the chapters
    std::string err;
    if (!gh::load_story(pack, cars, jobs, err)) { std::printf("  story: %s\n", err.c_str()); CHECK(false); return; }
    int originals_jobs = 0;
    gh::Mechanic done;
    for (const auto& j : jobs)
        if (j.id < 100) { ++originals_jobs; done.set_job_done(j.id); }
    if (originals_jobs != 31) {
        std::printf("  original story jobs: %d (want 31):", originals_jobs);
        for (const auto& j : jobs) if (j.id < 100) std::printf(" %d", j.id);
        std::printf("\n");
    }
    CHECK(originals_jobs == 31);
    for (bool december : {false, true}) {
        const gh::Job* next = gh::story_next(jobs, done, cars, false, december);
        if (next) std::printf("  Original story offers job %d after the 31\n", next->id);
        CHECK(next == nullptr);
    }
    // and from a fresh start it never jumps past the original jobs
    gh::Mechanic fresh;
    for (int step = 0; step < 40; ++step) {
        const gh::Job* next = gh::story_next(jobs, fresh, cars, false, true);
        if (!next) break;
        CHECK(next->id < 100);
        fresh.set_job_done(next->id);
    }
    gh::reset_kind_profiles();
}
