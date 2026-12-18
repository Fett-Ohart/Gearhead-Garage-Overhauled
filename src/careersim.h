// Career simulator (gap check P1, economy B1/B2): plays whole Enhanced careers without a screen, using the game's own
// story, job, skill, calendar, bills, bay, crew and money rules. tools/careerbot.cpp prints its reports; the money
// curve test (tests/test_economy.inc) checks its cash against the target curve (economy T1).
//
// Each step: the next story job when the story is ready for one (story_next + story_ready, specials now and then),
// else a random customer from the pool the game would use. Bench time is 10 s a part plus 1.5 s a bolt (the
// original story, 217 parts, is about an hour) times the profile's pace; it drives the calendar, bills and crew.
// Profiles (B1) play like different people: a careful one repairs what can be repaired and never wastes a part; a
// typical one is a bit slower, buys some parts new and now and then the wrong one, and flips a car now and then; a
// sloppy one is slow, buys most parts new and wastes more.
#pragma once

#include <map>
#include <string>
#include <vector>

#include "assets.h"
#include "cardef.h"
#include "jobgen.h"
#include "jobs.h"

namespace gh::sim {

struct Profile {
    std::string name = "typical";
    float pace = 1.0f;        // bench time x this
    float buy_new = 0.0f;     // share of worn parts bought new instead of repaired
    float wrong_part = 0.0f;  // chance a job wastes one part's price on the wrong part
    float flip_every = 0;     // jobs between car flips (0 never): buy a lot car, fix it, sell it
    float build_at = 3.0f;    // builds a bay when the cash is this many times its price
};
Profile profile(const std::string& name);  // "careful", "typical" (anything else), "sloppy", "active"

struct Options {
    bool owner = false, december = false, crew = true;
    bool shops = false;  // Phase 6: open extra shops (locations.h) as a sensible player would
    // Economy audit (Dec 17): the side systems an active player uses. smart_shops: hires the best manager reply,
    // answers shop questions wisely, fires a skimmer once the deposits come up short.
    bool haul = false, shows = false, service = false, trades = false, smart_shops = false;
    bool rare = false;        // rare hires (N1-N10) and rare finds (U19-U25) as main.cpp runs them
    float after_hours = 0;    // keep playing random jobs this long after everything is done
    Profile who;
};

struct World {
    CommentBook book;
    std::vector<CarInfo> cars;
    std::map<int, CarDef> defs;
    std::vector<Job> jobs;
    bool load(AssetPack& pack, std::string& err);
};

struct Milestone {
    std::string what;
    double hours = -1, cash = 0;
    int jobs = 0;
};
// Where the money went, by rank (0..4) and job type (0 random, 1 story).
struct Ledger { double jobs = 0, fee = 0, parts = 0, bills = 0, bays = 0, nparts = 0, bolts = 0, secs = 0; };

struct Career {
    std::vector<Milestone> marks;
    std::vector<std::string> problems;
    int jobs = 0, random_jobs = 0, story_jobs = 0, bays_built = 0, late_notices = 0, power_cuts = 0, seized = 0,
        fresh_starts = 0, last_chances = 0, hires = 0, crew_left = 0, crew_jobs = 0, flips = 0, comebacks = 0;
    int shops_opened = 0, managers_hired = 0, managers_fired = 0;
    double shop_in = 0, shop_out = 0;
    double crew_paid = 0, crew_yours = 0, crew_parts = 0, supplies = 0, wasted = 0, flip_profit = 0, mekada_fee = 0, comeback_cost = 0;
    bool game_over = false, everything = false;
    double low_cash = 1e9, peak_cash = 0, hours = 0;
    std::map<int, double> cash_at_hour;
    // Economy audit: money in (+) or out (-) by system, and the player's own bench minutes by system.
    std::map<std::string, double> net, mins;
    std::map<std::string, int> count;
    double shop_down = 0, shop_resale = 0, rig_spent = 0;
    // Content coverage (Fett, Dec 17): what this career saw.
    std::vector<int> jobs_done;                       // story and special job ids
    std::map<int, int> vehicles;                      // random/service/crew job vehicles by car id
    std::vector<std::string> rare_met, finds_seen;    // rare hire kinds; rare find ids that came up
    double everything_at = -1;  // cash at the first job after each whole hour of play
    Ledger ledger[5][2];
    double hours_at(const std::string& milestone) const;  // -1 when not reached
};

Career run(const World& w, const Options& o, unsigned seed);

}  // namespace gh::sim
