#include "achievements.h"

#include <algorithm>
#include <cctype>

#include "autocar.h"
#include "cardef.h"
#include "career.h"
#include "jobs.h"
#include "mechanic.h"
#include "records.h"

namespace gh {

const std::vector<Badge>& badges() {
    static const std::vector<Badge> b = {
        {"first_wrench", "First Wrench", "Finish your first job", false, 0},
        {"open_for_business", "Open for Business", "Finish 10 jobs", false, 0},
        {"regulars", "Regulars", "Finish 50 jobs", false, 1},
        {"lifer", "Lifer", "Finish 250 jobs", false, 2},
        {"grease_monkey", "Grease Monkey", "Bolt on 1,000 parts", false, 1},
        {"bolt_counter", "Bolt Counter", "Turn 10,000 bolts with the Air Ratchet", false, 2},
        {"say_cheese", "Say Cheese", "Take your first Camera photo", false, 0},
        {"photo_wall", "Photo Wall", "Take 50 Camera photos", false, 1},
        {"handy_now", "Handy Now", "Reach Handy", false, 0},
        {"expert_hands", "Expert Hands", "Reach Expert", false, 1},
        {"mekada", "Mekada", "Reach Mekada", false, 2},
        {"chapter_one", "Chapter One", "Finish the original story", false, 1},
        {"back_for_more", "Back for More", "Open Chapter 2", false, 0},
        {"barn_red", "Barn Red", "Finish Old Hanks barn job", false, 1},
        {"picketts_favourite", "Picketts Favorite", "Finish all of Mrs. Picketts jobs", false, 1},
        {"pit_crew_legend", "Pit Crew Legend", "Earn the Pit Crew Legend title", false, 2},
        {"santas_helper", "Santas Helper", "Finish the Santa job in December", false, 1},
        {"every_last_job", "Every Last Job", "Finish all 33 Chapter 2 jobs", false, 2},
        {"first_flip", "First Flip", "Sell a car for more than you paid for it and its parts", false, 0},
        {"five_figures", "Five Figures", "Have $10,000 in cash", false, 0},
        {"six_figures", "Six Figures", "Have $100,000 in cash", false, 2},
        {"big_spender", "Big Spender", "Spend $10,000 on parts", false, 1},
        {"top_dollar", "Top Dollar", "Sell one car for $10,000 or more", false, 1},
        {"auction_hawk", "Auction Hawk", "Win 10 auctions", false, 1},
        {"bargain_hunter", "Bargain Hunter", "Win an auction for under $500", false, 0},
        {"full_lot", "Full Lot", "Fill all 12 car lot places", false, 2},
        {"collector", "Collector", "Own 5 cars at once", false, 1},
        {"one_of_each", "One of Each", "Own each of the 14 official cars at some point", false, 2},
        {"junkyard_dog", "Junkyard Dog", "Buy 50 parts at the junkyard", false, 1},
        {"barn_find", "Barn Find", "Buy a rusty car and sell it repainted", false, 1},
        {"like_new", "Like New", "Get any car to 100% on every part", false, 1},
        {"ground_up", "Ground Up", "Fit every part of a car yourself, starting from a bare frame", false, 2},
        {"hoarder", "Hoarder", "Hold 200 parts in the Parts Bin", false, 1},
        {"fresh_coat", "Fresh Coat", "Do your first full repaint", false, 0},
        {"two_tone", "Two-Tone", "Paint a two-tone car", false, 0},
        {"finishing_school", "Finishing School", "Use Metallic, Pearl and Matte", false, 1},
        {"rainbow", "Rainbow", "Use 20 different colors", false, 1},
        {"rare_colours", "Rare Colors", "Unlock all 6 story colors", false, 2},
        {"sticker_book", "Sticker Book", "Put 25 different decals on cars", false, 1},
        {"rat_rod", "Rat Rod", "Finish a rat rod job with Rusty paint", false, 0},
        {"special_guest", "Special Guest", "Serve a special customer", false, 0},
        {"all_the_specials", "All the Specials", "Serve all 5 special customers", false, 2},
        {"above_and_beyond", "Above and Beyond", "Finish a job with every extra done", false, 0},
        {"clean_sheet", "Clean Sheet", "Finish 10 jobs in a row with every extra done", false, 2},
        {"ahead_of_schedule", "Ahead of Schedule", "Finish a deadline job in half the time (Job Timers: Normal)", false, 1},
        {"reward_car", "Reward Car", "Get a reward car", false, 0},
        {"lucky_break", "Lucky Break", "Get two reward cars in one career", false, 1},
        {"designer", "Designer", "Save your own car in the Car Editor", false, 0},
        {"model_maker", "Model Maker", "Make a car in the Model Creator", false, 1},
        {"road_test", "Road Test", "See your own car in a job or at auction", false, 1},
        {"private_seller", "Private Seller", "Sell a car to a buyer who came by your lot", false, 0},
        {"new_kid", "New Kid", "Meet the new teen customer", true, 0},
        {"read_the_manual", "Read the Manual", "Get 25 Assembly Error boxes", true, 0},
        {"night_owl", "Night Owl", "Play past 2 AM on your clock", true, 0},
        {"doom_driver", "Doom Driver", "Finish a job on the Doom Buggy", true, 1},
        {"open_wheel", "Open Wheel", "Finish a job on the Indycar", true, 1},
        // motorcycles (Enhanced): after the secret ones, so Legend still means badges 1-50
        {"first_bike_job", "First Bike Job", "Finish a job on a motorcycle", false, 0},
        {"bare_frame_bike", "Bare Frame Bike", "Build a bike up from a bare frame", false, 2},
        {"loud_pipes", "Loud Pipes", "Send a bike home with louder pipes", false, 0},
        {"two_wheel_collector", "Two-Wheel Collector", "Own 5 bikes", false, 1},
        {"track_day", "Track Day", "Win the track day", false, 1},
        {"kick_start", "Kick Start", "Start a bike that only has a kick lever", false, 0},
        {"sidecar_sweethearts", "Sidecar Sweethearts", "Get the anniversary sidecar ready", true, 1},
        {"two_wheel_legend", "Two-Wheel Legend", "Finish Chapter 3", false, 2},
        // Chapter 5, Big Rigs
        {"breaker_one_nine", "Breaker One-Nine", "Fix your first big rig for a trucker", false, 0},
        {"road_trip_ready", "Road Trip Ready", "Send a family off on a road trip", false, 1},
        {"best_of_show", "Best of Show", "Win the truck show", false, 1},
        {"home_on_the_road", "Home on the Road", "Turn a sleeper cab into a home", false, 1},
        {"king_of_the_road", "King of the Road", "Finish Chapter 5", false, 2},
        // customers (Enhanced): who comes through the door
        {"familiar_faces", "Familiar Faces", "Finish jobs for 25 different customers", false, 1},
        {"turnaround", "Turnaround", "Send 10 grumpy customers home smiling", false, 1},
        {"rush_hour", "Rush Hour", "Finish 5 rush jobs in time (Job Timers: Normal)", false, 1},
        {"the_usual", "The Usual", "Finish 5 jobs for the same customer", false, 0},
        {"finders_keepers", "Finders Keepers", "Find 3 cars for customers who asked", false, 1},
        {"hard_bargain", "Hard Bargain", "Stand firm on your price 5 times", false, 1},
        {"word_of_mouth", "Word of Mouth", "Get 5 customers sent by happy ones", false, 0},
        {"holiday_spirit", "Holiday Spirit", "Finish 3 holiday jobs", false, 1},
        {"know_everybody", "Know Everybody", "Finish a job for every regular in town", true, 2},
        {"legends_mechanic", "Legends Mechanic", "Fix the car of a racing legend", true, 2},
        {"shafted_by_santa", "Shafted by Santa", "Have a customer drive off in the night without paying", true, 1},
        {"every_holiday", "Every Holiday", "Finish a job on every holiday of the year", true, 2},
        // paint round 2: each opens a finish (paintunlock.h)
        {"full_spectrum", "Full Spectrum", "Use every color on the paint chart", true, 1},
        {"graveyard_shift", "Graveyard Shift", "Respray a whole car between midnight and 4 AM", true, 1},
        // off-road (Enhanced, Chapter 4): after the bike badges, so Legend still means badges 1-50
        {"mud_season", "Mud Season", "Finish a job on an ATV, kart, minibike or dune buggy", false, 0},
        {"pull_starter", "Pull Starter", "Finish a job on a machine with a pull start", false, 0},
        {"kart_kid", "Kart Kid", "Get the kart ready for the regional final", false, 1},
        {"beach_ready", "Beach Ready", "Win the beach parade", false, 1},
        {"winch_hero", "Winch Hero", "Send a machine home with a winch", false, 0},
        {"trail_fleet", "Trail Fleet", "Own an ATV, a kart, a minibike and a dune buggy at once", false, 1},
        {"six_wheels", "Six Wheels", "Finish a job on the six-wheeled Gator", true, 1},
        {"mud_season_champion", "Mud Season Champion", "Finish Chapter 4", false, 2},
        // gap check L3: the dyno, big rigs, every kind of vehicle, the shop's bays and the sell pile
        {"first_pull", "First Pull", "Run a vehicle on the dyno", false, 0},
        {"three_hundred_club", "300 Club", "Pull 300 hp on the dyno", false, 1},
        {"big_rig_regular", "Big Rig Regular", "Finish 10 jobs on semis, campers or RVs", false, 1},
        {"every_wheel", "Every Wheel", "Finish jobs on a car, a bike, an off-road machine and a big rig", false, 1},
        {"room_to_grow", "Room to Grow", "Build a second bay", false, 0},
        {"four_bay_garage", "Four-Bay Garage", "Build all four bays", false, 2},
        {"clean_sweep", "Clean Sweep", "Sell a full pile of 12 parts at once", false, 1},
        // crew flips (Enhanced, flips.h)
        {"big_score", "Big Score", "A crew flip clears $5,000 profit", false, 1},
        {"money_pit", "Money Pit", "Lose $1,500 or more on a crew flip", false, 0},
        // trades (Enhanced, trades.h)
        {"swap_meet", "Swap Meet", "Take 10 trades from customers", false, 1},
        {"fair_trade", "Fair Trade", "Turn down 10 trades for the cash", false, 0},
        {"phoenix", "Phoenix", "Bring a traded junk chassis back to 100% on every part", false, 2},
        // the finale (gap-check N11, recap.h)
        {"thanks_for_everything", "Thanks for Everything", "Finish every story chapter and throw the send-off party", false, 2},
        // JunkYard (Enhanced, yardstock.h)
        {"scavenger", "Scavenger", "Buy 25 parts at the JunkYard", false, 1},
        {"crusher_fodder", "Crusher Fodder", "Tow a whole wreck home from the JunkYard", false, 0},
        {"knuckle_buster", "Knuckle Buster", "Pull 10 parts off JunkYard wrecks yourself", false, 1},
        {"rare_find", "Rare Find", "Buy a rare find at the JunkYard", false, 1},
        // car shows (Enhanced, carshow.h): after the off-road badges, so Legend still means badges 1-50
        {"show_and_shine", "Show and Shine", "Enter a car show at the Expo Hall", false, 0},
        {"blue_ribbon", "Blue Ribbon", "Win your class at a car show", false, 1},
        {"grand_champion", "Grand Champion", "Win Best in Show", false, 1},
        {"trophy_case", "Trophy Case", "Take home 10 car show trophies", false, 2},
        {"show_sweep", "Sweep the Show", "Win every class at one show with three entries", false, 2},
        {"judges_pet", "Judges Pet", "Score 95 or more at a car show", true, 1},
        // diagnose jobs (Enhanced, gap check N5, diagnose.h)
        {"good_ear", "Good Ear", "Find the fault in a diagnose job without a wrong part", false, 0},
        {"master_diagnostician", "Master Diagnostician", "Get 10 diagnose jobs spot on", false, 2},
        {"not_fooled", "Not Fooled", "See through 5 misleading symptoms", false, 1},
        {"root_cause", "Root Cause", "Find what caused 5 chain reactions", false, 1},
        {"no_comebacks", "No Comebacks", "Finish 25 diagnose jobs in a row with nobody coming back", false, 2},
        {"sherlock", "Sherlock", "Crack a Mekada chain reaction with no wrong parts and at most one hint", true, 2},
        // farm tractors (Enhanced, story/farm.json): Farmer Earl, the fair, the show, the weather
        {"plowed_ahead", "Plowed Ahead", "Finish a job on a farm tractor", false, 0},
        {"field_day", "Field Day", "Finish 10 tractor jobs", false, 1},
        {"rain_check", "Rain Check", "Get 5 tractors back before the rain", false, 1},
        {"rusty_gold", "Rusty Gold", "Buy a rusty old tractor that sat in a barn for years", false, 0},
        {"old_iron", "Old Iron", "Win the antique tractor show", false, 1},
        {"full_pull", "Full Pull", "Win the county fair pull with Earl's puller", false, 2},
        {"old_friend", "Old Friend", "See Farmer Earl through all three of his visits", true, 2},
        {"mower_madness", "Mower Madness", "Turn a riding mower into a racer", true, 1},
        // holiday arcs (story/holidays.json, holiday pick K2): one per arc
        {"midnight_hearse", "The Midnight Hearse", "Get Count Vladimir's hearse to his haunted house by midnight", false, 1},
        {"grand_marshal", "Grand Marshal", "Get Mayor Hollis to his own Fourth of July parade on time", false, 1},
        {"over_the_river", "Over the River", "Get the Hendersons to Grandma's and back for Thanksgiving", false, 1},
        {"luck_of_the_irish", "Luck of the Irish", "Get Seamus to the front row of the St. Patrick's parade", false, 1},
        {"happily_ever_after", "Happily Ever After", "Get Danny and Rosa's car to the wedding with nobody the wiser", false, 1},
        {"egg_cellent", "Egg-cellent", "Get the Easter Bunny's car hopping again before sunrise on Easter morning", false, 1},
        // StoreRoom (storeroom.h, round 1 H4)
        {"pack_rat", "Pack Rat", "Put 100 parts on the StoreRoom shelves", false, 1},
        {"called_it", "Called It", "Take a shelved part to a car you bought after you shelved it", false, 1},
        // shop growth N10: rare hires (rarehires.h)
        {"took_a_chance", "Took a Chance", "Take in a stray and see them reach Expert", true, 1},
        {"family", "Family", "Keep every rare hire you took in for 300 days", true, 2},
        // extra shops (Enhanced, locations.h L8)
        {"absentee_owner", "Absentee Owner", "Your extra shops make you a profit for 24 weeks", false, 1},
        {"good_judge", "Good Judge", "Keep one shop manager for 26 weeks", false, 1},
        {"caught_red_handed", "Caught Red-Handed", "Fire a shop manager who was skimming", false, 0},
        {"legend", "Legend", "Finish Chapter 2, reach Mekada, take a car bought as Junk to 100% on every part, and earn badges 1-50",
         true, 3},
    };
    return b;
}

namespace {
// Every Holiday (secret): a job finished on each of these (talk When::holiday()), counted as stats "holiday:<name>".
const char* kHolidays[] = {"groundhog", "valentine", "stpatrick", "easter", "mothersday", "fathersday",
                           "july4", "halloween", "thanksgiving", "christmas", "newyear"};
const char* kStoryPaints[] = {"ranger_green", "candy_apple_red", "primer_grey", "barn_red", "harvest_gold", "pit_crew_orange"};
int with_prefix(const Mechanic& m, const std::string& prefix) {
    int n = 0;
    for (auto it = m.stats.lower_bound(prefix); it != m.stats.end() && it->first.compare(0, prefix.size(), prefix) == 0; ++it) ++n;
    return n;
}
bool all_done(const Mechanic& m, int first, int last) {
    for (int i = first; i <= last; ++i)
        if (!m.job_done(i)) return false;
    return true;
}
bool has(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
std::string num(int n) { return std::to_string(n); }

bool goal_met(const std::string& id, const Mechanic& m, const BadgeFacts& f) {
    const double jobs = m.completed_job_count() + m.random_done;
    const double photos = std::max(stat(m, "photos"), double(f.photos));
    if (id == "first_wrench") return jobs >= 1;
    if (id == "open_for_business") return jobs >= 10;
    if (id == "regulars") return jobs >= 50;
    if (id == "lifer") return jobs >= 250;
    if (id == "grease_monkey") return stat(m, "parts_on") >= 1000;
    if (id == "bolt_counter") return stat(m, "bolts") >= 10000;
    if (id == "say_cheese") return photos >= 1;
    if (id == "photo_wall") return photos >= 50;
    if (id == "handy_now") return m.skill >= 2;
    if (id == "expert_hands") return m.skill >= 3;
    if (id == "mekada") return m.skill >= 4;
    if (id == "chapter_one") return f.jobs && !f.jobs->empty() && m.completed_job_count() > 0 && chapter1_done(m, *f.jobs);
    if (id == "back_for_more") return m.chapter2_opened || m.job_done(kChapter2First);
    if (id == "barn_red") return m.job_done(120);
    if (id == "picketts_favourite") return m.job_done(101) && m.job_done(103) && m.job_done(105) && m.job_done(107) && m.job_done(109);
    if (id == "pit_crew_legend") return has(m.titles, "Pit Crew Legend") || m.job_done(kFinaleJob);
    if (id == "santas_helper") return m.job_done(kDecemberLast);
    if (id == "midnight_hearse") return m.job_done(kHolidayFirst + 2);
    if (id == "grand_marshal") return m.job_done(kHolidayFirst + 12);
    if (id == "over_the_river") return m.job_done(kHolidayFirst + 21);
    if (id == "luck_of_the_irish") return m.job_done(kHolidayFirst + 32);
    if (id == "happily_ever_after") return m.job_done(kHolidayFirst + 42);
    if (id == "egg_cellent") return m.job_done(kHolidayFirst + 52);
    if (id == "took_a_chance") return stat(m, "rare_teen_expert") >= 1;
    if (id == "family") return stat(m, "rare_family") >= 1;
    if (id == "every_last_job") return all_done(m, kChapter2First, kDecemberLast);
    if (id == "first_flip") return stat(m, "flips") >= 1;
    if (id == "five_figures") return m.cash >= 10000.0f;
    if (id == "six_figures") return m.cash >= 100000.0f;
    if (id == "big_spender") return stat(m, "spent_parts") >= 10000;
    if (id == "top_dollar") return stat(m, "best_sale") >= 10000;
    if (id == "private_seller") return stat(m, "private_sales") >= 1;
    if (id == "auction_hawk") return stat(m, "cars_bought") >= 10;
    if (id == "bargain_hunter") return stat(m, "cheap_wins") >= 1;
    if (id == "full_lot") return m.own_car_count() >= Mechanic::kLotSize;
    if (id == "collector") return m.own_car_count() >= 5;
    if (id == "one_of_each") {
        if (f.official_cars.empty()) return false;
        for (int c : f.official_cars)
            if (stat(m, "car:" + num(c)) < 1) return false;
        return true;
    }
    if (id == "junkyard_dog") return stat(m, "yard_parts") >= 50;
    if (id == "barn_find") return stat(m, "barn_finds") >= 1;
    if (id == "like_new") return stat(m, "like_new") >= 1;
    if (id == "ground_up") return stat(m, "ground_up") >= 1;
    if (id == "hoarder") return stat(m, "bin_most") >= 200;
    if (id == "fresh_coat") return stat(m, "repaints") >= 1;
    if (id == "two_tone") return stat(m, "two_tone") >= 1;
    if (id == "finishing_school") return stat(m, "finish:1") >= 1 && stat(m, "finish:2") >= 1 && stat(m, "finish:3") >= 1;
    if (id == "rainbow") return with_prefix(m, "color:") >= 20;
    if (id == "rare_colours") {
        for (const char* p : kStoryPaints) if (!has(m.paints, p)) return false;
        return true;
    }
    if (id == "sticker_book") return with_prefix(m, "decal:") >= 25;
    if (id == "rat_rod") return stat(m, "rat_rods") >= 1;
    if (id == "special_guest") { for (int i = 140; i <= 144; ++i) if (m.job_done(i)) return true; return false; }
    if (id == "all_the_specials") return all_done(m, 140, 144);
    if (id == "above_and_beyond") return stat(m, "extras_jobs") >= 1;
    if (id == "clean_sheet") return stat(m, "extras_streak_best") >= 10;
    if (id == "ahead_of_schedule") return stat(m, "half_time") >= 1;
    if (id == "reward_car") return m.reward_cars >= 1;
    if (id == "lucky_break") return m.reward_cars >= 2;
    if (id == "designer") return f.made_custom;
    if (id == "model_maker") return f.made_model;
    if (id == "road_test") return stat(m, "road_test") >= 1;
    if (id == "new_kid") return stat(m, "new_kid") >= 1;
    if (id == "read_the_manual") return stat(m, "assembly_errors") >= 25;
    if (id == "night_owl") return stat(m, "night_owl") >= 1;
    if (id == "doom_driver") return stat(m, "job_car:dbuggy") >= 1;
    if (id == "open_wheel") return stat(m, "job_car:indycar") >= 1;
    if (id == "first_bike_job") return stat(m, "bike_jobs") >= 1;
    if (id == "bare_frame_bike") return stat(m, "bike_ground_up") >= 1 || m.job_done(kChapter3Last);
    if (id == "loud_pipes") return stat(m, "loud_pipes") >= 1;
    if (id == "two_wheel_collector") {
        int n = 0;
        for (const auto& c : m.cars) n += !c.job_car && shipped_bike_id(c.car_id);
        return n >= 5;
    }
    if (id == "track_day") return m.job_done(208);
    if (id == "kick_start") return stat(m, "kick_start") >= 1;
    if (id == "sidecar_sweethearts") return m.job_done(210);
    if (id == "two_wheel_legend") return all_done(m, kChapter3First, kChapter3Last);
    if (id == "breaker_one_nine") return m.job_done(kChapter5First);
    if (id == "road_trip_ready") return m.job_done(265);
    if (id == "best_of_show") return m.job_done(268);
    if (id == "home_on_the_road") return m.job_done(270);
    if (id == "king_of_the_road") return all_done(m, kChapter5First, kChapter5Last);
    if (id == "familiar_faces") return stat(m, "people_met") >= 25;
    if (id == "turnaround") return stat(m, "turned_around") >= 10;
    if (id == "rush_hour") return stat(m, "rush_on_time") >= 5;
    if (id == "the_usual") return stat(m, "best_regular") >= 5;
    if (id == "finders_keepers") return stat(m, "found_cars") >= 3;
    if (id == "hard_bargain") return stat(m, "firm_kept") >= 5;
    if (id == "word_of_mouth") return stat(m, "referrals") >= 5;
    if (id == "holiday_spirit") return stat(m, "holiday_jobs") >= 3;
    if (id == "know_everybody") return stat(m, "met_everyone") >= 1;
    if (id == "legends_mechanic") return has(m.titles, "Legends Mechanic");
    if (id == "shafted_by_santa") return stat(m, "shafted_by_santa") >= 1;
    if (id == "every_holiday") {
        for (const char* h : kHolidays) if (stat(m, std::string("holiday:") + h) < 1) return false;
        return true;
    }
    if (id == "full_spectrum") {
        for (int i = 0; i < 27; ++i) if (stat(m, "color:" + std::to_string(i)) < 1) return false;
        return true;
    }
    if (id == "graveyard_shift") return stat(m, "graveyard_paint") >= 1;
    if (id == "mud_season") return stat(m, "offroad_jobs") >= 1;
    if (id == "pull_starter") return stat(m, "pull_start") >= 1;
    if (id == "kart_kid") return m.job_done(235);
    if (id == "beach_ready") return m.job_done(238);
    if (id == "winch_hero") return stat(m, "winch_jobs") >= 1;
    if (id == "trail_fleet") return stat(m, "fleet:atv") > 0 && stat(m, "fleet:kart") > 0 && stat(m, "fleet:mini") > 0 && stat(m, "fleet:buggy") > 0;
    if (id == "six_wheels") return stat(m, "job_car:john_deere_gator_6x4") >= 1;
    if (id == "mud_season_champion") return all_done(m, kChapter4First, kChapter4Last);
    if (id == "first_pull") return stat(m, "dyno_runs") >= 1;
    if (id == "three_hundred_club") return stat(m, "dyno_best") >= 300;
    if (id == "big_rig_regular") return stat(m, "rig_jobs") >= 10;
    if (id == "every_wheel")
        return stat(m, "car_jobs") >= 1 && stat(m, "bike_jobs") >= 1 && stat(m, "offroad_jobs") >= 1 && stat(m, "rig_jobs") >= 1;
    if (id == "room_to_grow") return m.bays >= 2;
    if (id == "four_bay_garage") return m.bays - (m.bike_bay >= 1 && m.bike_bay < m.bays ? 1 : 0) >= 4;  // full bays (the bike bay is extra)
    if (id == "clean_sweep") return stat(m, "pile_best") >= 12;
    if (id == "pack_rat") return stat(m, "parts_stored") >= 100;
    if (id == "called_it") return stat(m, "called_it") >= 1;
    if (id == "swap_meet") return stat(m, "trades") >= 10;
    if (id == "big_score") return stat(m, "flip_big_score") >= 1;
    if (id == "money_pit") return stat(m, "flip_money_pit") >= 1;
    if (id == "fair_trade") return stat(m, "trades_declined") >= 10;
    if (id == "phoenix") return stat(m, "phoenix") >= 1;
    if (id == "thanks_for_everything") return stat(m, "finale") >= 1;
    if (id == "scavenger") return stat(m, "yard_parts") >= 25;
    if (id == "crusher_fodder") return stat(m, "yard_wrecks") >= 1;
    if (id == "knuckle_buster") return stat(m, "yard_pulls") >= 10;
    if (id == "rare_find") return stat(m, "yard_rares") >= 1;
    if (id == "show_and_shine") return stat(m, "shows_entered") >= 1;
    if (id == "blue_ribbon") return stat(m, "show_wins") >= 1;
    if (id == "grand_champion") return stat(m, "show_best_in_show") >= 1;
    if (id == "trophy_case") return stat(m, "show_trophies") >= 10;
    if (id == "show_sweep") return stat(m, "show_sweep") >= 1;
    if (id == "absentee_owner") return stat(m, "shop_profit_weeks") >= 24;
    if (id == "good_judge") return stat(m, "manager_weeks_best") >= 26;
    if (id == "caught_red_handed") return stat(m, "caught_skimmer") >= 1;
    if (id == "judges_pet") return stat(m, "show_best_score") >= 95;
    if (id == "good_ear") return stat(m, "diag_spot_on") >= 1;
    if (id == "master_diagnostician") return stat(m, "diag_spot_on") >= 10;
    if (id == "not_fooled") return stat(m, "diag_not_fooled") >= 5;
    if (id == "root_cause") return stat(m, "diag_root") >= 5;
    if (id == "no_comebacks") return stat(m, "diag_best_streak") >= 25;
    if (id == "sherlock") return stat(m, "diag_sherlock") >= 1;
    if (id == "plowed_ahead") return stat(m, "tractor_jobs") >= 1;
    if (id == "field_day") return stat(m, "tractor_jobs") >= 10;
    if (id == "rain_check") return stat(m, "rain_beaten") >= 5;
    if (id == "rusty_gold") return stat(m, "barn_finds") >= 1;
    if (id == "old_iron") return m.job_done(304);
    if (id == "full_pull") return m.job_done(302);
    if (id == "old_friend") return m.job_done(300) && m.job_done(301) && m.job_done(302);
    if (id == "mower_madness") return m.job_done(305);
    if (id == "legend") {
        if (!all_done(m, kChapter2First, kActs.back().last) || m.skill < 4 || stat(m, "junk_restored") < 1) return false;
        for (int i = 0; i < kLegendNeeds; ++i)
            if (!badge_earned(m, badges()[size_t(i)].id)) return false;
        return true;
    }
    return false;
}
}  // namespace

bool badge_earned(const Mechanic& m, const std::string& id) { return m.dates.count("badge:" + id) > 0; }

std::string badge_date(const Mechanic& m, const std::string& id) {
    auto it = m.dates.find("badge:" + id);
    return it == m.dates.end() ? std::string() : it->second;
}

int badges_earned(const Mechanic& m) {
    int n = 0;
    for (const auto& b : badges()) n += badge_earned(m, b.id) ? 1 : 0;
    return n;
}

std::vector<int> award_badges(Mechanic& m, const BadgeFacts& f, const std::string& date) {
    // the cars owned now count toward One of Each; the fullest Parts Bin seen toward Hoarder is kept by the caller
    for (const auto& c : m.cars)
        if (!c.job_car && c.car_id >= 0) m.stats["car:" + num(c.car_id)] = 1;
    // Trail Fleet: the off-road kinds owned right now (ATV and side-by-side ids 650-699, karts 700-749)
    for (const char* k : {"fleet:atv", "fleet:kart", "fleet:mini", "fleet:buggy"}) m.stats.erase(k);
    for (const auto& c : m.cars) {
        if (c.job_car) continue;
        if (c.car_id >= 650 && c.car_id <= 699) m.stats["fleet:atv"] = 1;
        else if (c.car_id >= 700 && c.car_id <= 749) m.stats["fleet:kart"] = 1;
        else if (minibike_id(c.car_id)) m.stats["fleet:mini"] = 1;
        else if (buggy_id(c.car_id)) m.stats["fleet:buggy"] = 1;
    }
    std::vector<int> out;
    const auto& list = badges();
    for (size_t i = 0; i < list.size(); ++i) {  // in order, so Legend sees badges earned this same check
        if (badge_earned(m, list[i].id) || !goal_met(list[i].id, m, f)) continue;
        m.dates["badge:" + std::string(list[i].id)] = date.empty() ? "Today" : date;
        out.push_back(int(i));
    }
    return out;
}

void note_workshop_car(Mechanic& m, const OwnedCar& c, const Auto& car) {
    const std::string n = num(c.career_num);
    if (car.fitted().size() <= 1) {  // the frame alone (or nothing)
        m.stats["bare:" + n] = 1;
        return;
    }
    if (!car_complete(car, 0)) return;
    if (m.stats.count("bare:" + n)) {
        m.stats["ground_up"] = 1;
        if (car.def().kind == VehicleKind::bike) m.stats["bike_ground_up"] = 1;
    }
    for (const auto& p : car.fitted())
        if (p.condition < 3) return;
    m.stats["like_new"] = 1;
    if (m.stats.count("rusty:" + n)) m.stats["junk_restored"] = 1;
    if (m.stats.count("chassis:" + n) && !m.stats.count("phoenix:" + n)) {  // a traded junk chassis back to 100% (trades C5)
        m.stats["phoenix:" + n] = 1;
        m.stats["phoenix"] += 1;
        m.stats["phoenix_last"] = double(c.career_num);  // the car whose photo goes on the bay wall
    }
}

void note_job_paid(Mechanic& m, const Job& j, const Auto* car, int seconds_on_job, const std::string& car_folder) {
    std::string folder = car_folder;
    for (char& ch : folder) ch = char(std::tolower(static_cast<unsigned char>(ch)));
    if (!folder.empty()) m.stats["job_car:" + folder] += 1;
    if (car) {  // off-road: ATVs, karts, minibikes and the dune buggies; pull starts and winches
        const CarDef& d = car->def();
        if (d.kind_id == "atv" || d.kind_id == "kart" || (d.kind == VehicleKind::bike && minibike_id(d.id)) || (d.enhanced && buggy_id(d.id)))
            m.stats["offroad_jobs"] += 1;
        bool pull = false, winch = false;
        for (const auto& f : car->fitted())
            if (const PartDef* pd = d.part(f.id)) {
                pull |= pd->name == "Recoil Starter";
                winch |= pd->name == "Winch";
            }
        if (pull) m.stats["pull_start"] += 1;
        if (winch) m.stats["winch_jobs"] += 1;
    }
    if (car) {  // gap check L3: the kinds of vehicle worked on (Every Wheel, Big Rig Regular)
        const CarDef& d = car->def();
        const bool offroad = d.kind_id == "atv" || d.kind_id == "kart" || (d.kind == VehicleKind::bike && minibike_id(d.id)) ||
                             (d.enhanced && buggy_id(d.id));
        if (d.kind_id == "rig" || d.kind_id == "camper" || d.kind_id == "rv") m.stats["rig_jobs"] += 1;
        else if (d.kind_id == "tractor") {
            m.stats["tractor_jobs"] += 1;
            // J10 harvest rush: a tractor job at harvest sends the next few farmers your way, then a rest
            if ((pick_month() == 9 || pick_month() == 10) && stat(m, "rush_cool") <= 0) {
                m.stats["harvest_rush"] = 3;
                m.stats["rush_cool"] = 8;
            }
        }
        if (m.stats.count("rush_cool") && m.stats["rush_cool"] > 0) m.stats["rush_cool"] -= 1;
        else if (d.kind == VehicleKind::car && !offroad && (d.kind_id.empty() || d.kind_id == "car")) m.stats["car_jobs"] += 1;
    }
    if (car && car->def().kind == VehicleKind::bike) {  // a bike job; louder pipes = any exhaust upgrade on it
        m.stats["bike_jobs"] += 1;
        for (const auto& f : car->fitted()) {
            const PartDef* d = car->def().part(f.id);
            if (!d || !d->custom) continue;
            for (const char* w : {"Pipe", "Exhaust", "Muffler", "Chamber"})
                if (d->name.find(w) != std::string::npos) { m.stats["loud_pipes"] += 1; return note_job_extras(m, j, car, seconds_on_job); }
        }
    }
    note_job_extras(m, j, car, seconds_on_job);
}

void note_job_extras(Mechanic& m, const Job& j, const Auto* car, int seconds_on_job) {
    if (j.extras.empty() || !car) return;
    bool all = extras_done(j, *car, m), rusty = false;
    for (const auto& e : j.extras) {
        if (e.kind == Job::Extra::deadline) {
            const int mins = deadline_minutes(j, e);
            if (mins <= 0) continue;  // Job Timers: Off
            if (seconds_on_job > mins * 60) all = false;
            else if (car->def().kind_id == "tractor") m.stats["rain_beaten"] += 1;  // Rain Check: a tractor back in time
            else if (seconds_on_job * 2 <= mins * 60 && job_timers() == JobTimers::normal) m.stats["half_time"] += 1;
        }
        if (e.kind == Job::Extra::rusty && extra_done(e, j, *car, m)) rusty = true;
    }
    if (rusty) m.stats["rat_rods"] += 1;
    if (all) {
        m.stats["extras_jobs"] += 1;
        m.stats["extras_streak"] += 1;
        best_stat(m, "extras_streak_best", m.stats["extras_streak"]);
    } else {
        m.stats["extras_streak"] = 0;
    }
}

void note_car_bought(Mechanic& m, const OwnedCar& c, float price) {
    m.stats["cars_bought"] += 1;
    if (tractor_id(c.car_id) && c.worn >= 3) m.stats["barn_finds"] += 1;  // Rusty Gold: a rusty old tractor
    if (price < 500) m.stats["cheap_wins"] += 1;
    if (c.worn >= 3) m.stats["rusty:" + num(c.career_num)] = 1;
}

void note_car_sold(Mechanic& m, const OwnedCar& c, float price) {
    m.stats["cars_sold"] += 1;
    best_stat(m, "best_sale", price);
    if (price > c.purchase_cost + c.repair_cost) m.stats["flips"] += 1;
    if (m.stats.count("rusty:" + num(c.career_num)) && c.worn < 3) m.stats["barn_finds"] += 1;
}

SecretCount secret_count(const Mechanic& m) {
    SecretCount c;
    for (const auto& b : badges())
        if (b.secret) { ++c.total; c.found += badge_earned(m, b.id) ? 1 : 0; }
    return c;
}

std::string secret_line(const Mechanic& m) {
    const SecretCount c = secret_count(m);
    return "Secret " + std::to_string(c.found) + " of " + std::to_string(c.total) + " found, " +
           std::to_string(c.total - c.found) + " left.";
}

bool earn_title(Mechanic& m, const std::string& name, const std::string& how, const std::string& date) {
    if (name.empty() || std::find(m.titles.begin(), m.titles.end(), name) != m.titles.end()) return false;
    m.titles.push_back(name);
    m.dates["title:" + name] = date;
    if (!how.empty()) m.dates["title_how:" + name] = how;
    return true;
}

std::string story_title_how(int job_id) {
    if (holiday_job(job_id)) return "Finished a holiday story";
    const int ch = job_id >= kChapter5First ? 5 : job_id >= kChapter4First ? 4 : job_id >= kChapter3First ? 3
                 : job_id >= kChapter2First ? 2 : 1;
    return "Finished a Chapter " + std::to_string(ch) + " story job";
}

TitleInfo title_info(const Mechanic& m, const std::string& name) {
    TitleInfo t;
    t.name = name;
    if (auto it = m.dates.find("title:" + name); it != m.dates.end()) t.date = it->second;
    if (auto it = m.dates.find("title_how:" + name); it != m.dates.end()) t.how = it->second;
    t.rare = title_rank(name) >= 3;
    for (const auto& b : badges()) t.secret = t.secret || (b.secret && name == b.name);
    if (t.how.empty())
        t.how = name == "The Car Whisperer" ? "A rare reward for cracking a hard diagnose job"
              : name == "Legends Mechanic"  ? "Fixed the car of a racing legend"
                                            : "A story job reward";
    if (t.rare && t.secret) t.note = "Rare and secret! Hardly anyone finds this one. Congratulations!";
    else if (t.rare) t.note = "Rare! Only a lucky few ever earn it. Congratulations!";
    else if (t.secret) t.note = "Secret! You found a hidden one. Congratulations!";
    return t;
}

}  // namespace gh
