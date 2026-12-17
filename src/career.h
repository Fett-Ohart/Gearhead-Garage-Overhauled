// Enhanced career pacing (not in the original): slower skill levels, story jobs spaced out by random jobs,
// and fees tuned so the story takes four to five times as long. Original mode never calls any of this.
#pragma once

#include <array>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "dyno.h"
#include "assets.h"
#include "autocar.h"
#include "cardef.h"
#include "decals.h"
#include "jobs.h"
#include "paint.h"
#include "mechanic.h"

namespace gh {

inline constexpr int kChapter2First = 100;  // story job numbers from here on belong to Chapter 2

// A Chapter 2 act: its job numbers and the skill level it waits for.
struct Act { int first, last, min_skill; };
inline constexpr std::array<Act, 5> kActs{{
    {100, 109, 2},  // Act 1: Ranger Rita and Mrs. Pickett
    {110, 116, 2},  // Act 2: Slick Vinnie and returning customers
    {117, 120, 3},  // Act 3: Old Hank
    {121, 124, 3},  // Act 4: the restoration
    {125, 129, 4},  // Act 5: race season
}};
inline constexpr int kDecemberFirst = 130, kDecemberLast = 132;
// Holiday arcs (story/holidays.json, Enhanced, Holiday Events = Full): short runs of jobs with a holiday's own people
// (Count Vladimir's Midnight Hearse at Halloween...). Each job is only offered on its holiday (by the PC date), in
// number order, once Chapter 1 is done; a run left unfinished picks up again the next year.
inline constexpr int kHolidayFirst = 1500, kHolidayLast = 1599;  // (under 2048: Mechanic::completed_jobs has a bit for each)
bool holiday_job(int id);
// The next undone holiday arc job for this holiday ("" none), or nullptr.
const Job* holiday_next(const std::vector<Job>& jobs, const Mechanic& m, const std::vector<CarInfo>& cars,
                        const std::string& holiday);
// Chapter 3 "Two Wheels" (story/chapter3.json, Enhanced): opens once Chapter 2 is done. Four acts of three.
inline constexpr int kChapter3First = 200, kChapter3Last = 211;
bool chapter3_job(int id);
// Chapter 4 "Mud Season" (story/chapter4.json, Enhanced): opens once Chapter 3 is done. ATVs, karts, minibikes and
// dune buggies; four acts of three. Its special customers are 250-254.
inline constexpr int kChapter4First = 230, kChapter4Last = 241;
bool chapter4_job(int id);
// Chapter 5 "Big Rigs" (story/chapter5.json, Enhanced): semis, campers and RVs; opens once Chapter 3 is done. Four acts
// of three, plus five special customers (280-284) who only come once it has opened. Opening it opens the semis.
inline constexpr int kChapter5First = 260, kChapter5Last = 271, kChapter5SpecialFirst = 280, kChapter5SpecialLast = 284;
bool chapter5_job(int id);
bool chapter5_special(int id);

// Where a story job sits in the story: its own number, or for a job placed with "after" the number it follows (so it
// belongs to that job's act and comes right after it).
int story_slot(const Job& j);
// Every story job in the list with a number below the act (or chapter) done. Jobs not in the list count as done.
bool chapter1_done(const Mechanic& m, const std::vector<Job>& jobs);
// Every non-special story job placed in first..last is done.
bool story_range_done(const Mechanic& m, const std::vector<Job>& jobs, int first, int last);
bool act_done(const Mechanic& m, const std::vector<Job>& jobs, int act);

// Which levels the Enhanced rules have reached (index 1..4; 0 unused). Each level needs all of its goals:
// Novice 9 story jobs; Handy 20 story jobs, $10,000 and 5 random jobs; Expert Chapter 1 and Acts 1-2,
// $25,000 and 15 random jobs; Mekada Acts 3-4, 30 random jobs and the Mekada test's fee paid (economy W2). Owned cars
// don't count.
// What each Enhanced level needs apart from its rank test (shop growth R3).
std::array<bool, 5> base_levels(const Mechanic& m, const std::vector<Job>& jobs);
std::array<bool, 5> enhanced_levels(const Mechanic& m, const std::vector<Job>& jobs);
// R3: Handy, Expert and Mekada each need the trade school's test car passed (ranks.h); the Sandbox skips it.
// The rank whose test is due now (everything else for it done, not passed, not waiting after a fail), or -1.
int rank_test_due(const Mechanic& m, const std::vector<Job>& jobs);
// Everything for the Mekada test but its fee (econ::pay_mekada_fee), as an Expert.
bool mekada_test_ready(const Mechanic& m, const std::vector<Job>& jobs);
std::optional<std::string> check_skill_enhanced(Mechanic& m, const std::vector<Job>& jobs);

// A story job's fee: Enhanced trims the one job that paid a third of the whole story.
float story_fee(const Job& j, bool enhanced, bool owner = false);  // owner: Owner mode pays less (economy T4)
// Customer time limits grow with the work a vehicle takes (Fett, 2026-12-13): its stock bolts against the longest
// original car (73), at least 1 and at most 4. Every original car in Original is at 1, so nothing changes there.
float work_time_scale(const CarDef& def);
// A customer's "back within n minutes" for this vehicle: n times work_time_scale, to the nearest 5 minutes
// (and x1.5 with Job Timers on Relaxed).
int job_minutes(int minutes, const CarDef* def);
// Settings Job Timers (Enhanced, gap check A2). The game sets it from Settings::timers_for, so Original mode and
// Owner mode always play Normal. Relaxed: new deadlines get half as long again and the auction floor bids slower.
// Off: customers ask for no deadline (no rush jobs either) and story deadlines are dropped. Normal: as before.
enum class JobTimers { normal, relaxed, off };
JobTimers job_timers_from(const std::string& setting);  // "relaxed", "off", anything else Normal
void set_job_timers(JobTimers t);
JobTimers job_timers();
// How much longer the auction floor takes to bid and to drop the hammer (1, or 1.5 with Relaxed or Off).
float auction_pace();
// A deadline's minutes as they play now. Random jobs (kRandomJobId) got their minutes when they were made; a story
// job's fixed minutes grow x1.5 on Relaxed (to the nearest 5) and are 0 (no deadline) on Off.
int deadline_minutes(const Job& j, const Job::Extra& e);
// Vehicle types whose shipped vehicles must pass tools/kitcheck.py (data/kinds "standard"). "all" (vehicle audit,
// Dec 14 2026): every type, and a shipped type with no standard list fails too.
inline constexpr const char* kKitEnforced = "all";

// Random jobs needed before the next story customer turns up (Enhanced): none for the first three story
// jobs, then 1-2 in Chapter 1 and 2-4 in Chapter 2 (1 before a job placed "after" another). The roll is kept on the
// mechanic so it stays put.
int story_gap(const Mechanic& m, const Job& next);
bool story_ready(const Mechanic& m, const Job& next);

// Chapter 2 jobs from story/chapter2.json: a readable list (car by folder, parts by name, faces from the random
// customers' pictures) turned into ordinary jobs. Fails with a message on any unknown car, part or field.
// Cars are read with their Enhanced parts kit merged whatever the switch says (from kits, else from pack), so a job may
// name kit parts. A job marked "kit": true that names a part its car doesn't have (no kit for it) is left out quietly.
// "after": <job number> places a job in the story right after that one (story_slot).
bool parse_story(const nlohmann::json& doc, const AssetPack& pack, const std::vector<CarInfo>& cars, std::vector<Job>& out,
                 std::string& error, const AssetPack* kits = nullptr);
bool load_story(const AssetPack& pack, const std::vector<CarInfo>& cars, std::vector<Job>& out, std::string& error,
                const AssetPack* kits = nullptr);

// The next story job. Original: the lowest undone job below 100, like the original. Enhanced: the December jobs
// first in December (once Chapter 1 is done), then Chapter 1, then Chapter 2 act by act; when the next act
// waits for a skill level, nothing, and gate_act says which act (else -1). Gaps (story_ready) are the caller's.
const Job* story_next(const std::vector<Job>& jobs, const Mechanic& m, const std::vector<CarInfo>& cars, bool enhanced,
                      bool december, int* gate_act = nullptr);
bool is_december_job(int id);
// What a random customer says when an act's gate is closed ("Heard Old Hank is looking for a mechanic...").
const char* gate_rumour(int act);
inline constexpr int kHeavyBayGate = 10;  // gate_act when Chapter 5 waits for the shop's Heavy Bay (Shop Plans)
// The note before the first Chapter 2 job.
extern const char* const kChapter2Title;
extern const char* const kChapter2Note;
extern const char* const kChapter3Title;
extern const char* const kChapter3Note;
extern const char* const kChapter4Title;
extern const char* const kChapter4Note;
extern const char* const kChapter5Title;
extern const char* const kChapter5Note;

// The paint chart's 27 colors by name, as customers ask for them ("Forest Green"); "" out of range.
const char* paint_name(int index);
// The extra rules under a job's request ("Paint: the whole car Forest Green. Budget: $400. Engine only."), or "".
std::string job_rules(const Job& j);
// Money spent on the job's car since it came in, against the budget (0 = none).
bool over_budget(const Job& j, float spent);

// Reward cars (Enhanced). Never within 15 jobs of the last one. A story payoff (reward_car) has a 1 in 4 chance,
// two at most in Chapter 2, and the finale (job 129) always gives one if none came yet. A random job, from
// Handy up, about 1 in 150: the customer offers a car instead of the fee.
inline constexpr int kCarCooldown = 15, kStoryCarMax = 2, kFinaleJob = 129;
bool story_car_due(const Mechanic& m, const Job& j, float roll);
bool random_car_due(const Mechanic& m, float roll);

// Special customers (Enhanced): rare hand-written jobs ("special": true in the story file) that come in place of a
// random customer, from Handy up, about 1 in 40, never within 10 random jobs of the last one, each only once. Each
// unlocks something for good (a sticker in the catalog, the Pearl finish).
inline constexpr int kSpecialOdds = 40, kSpecialGap = 10, kSpecialOddsLate = 25;  // late: once Chapter 5 opens (C2)
bool special_due(const Mechanic& m, float roll);
const Job* pick_special(const std::vector<Job>& jobs, const Mechanic& m, const std::vector<CarInfo>& cars, float roll);
// Shop growth U13: secret customers (story/farm.json 320-324), special customers who only come once a hidden
// condition is met (sandbox: always). The line says how many of them the career has met.
struct SecretCustomer {
    int id;
    const char* name;
    const char* how;
};
const std::vector<SecretCustomer>& secret_customers();
bool secret_customer(int id);
bool secret_customer_open(int id, const Mechanic& m);
std::string secret_customer_line(const Mechanic& m);
// Why a customer would hand over a car (picked by roll), and the question that follows.
std::string car_offer_text(const std::string& car_name, float fee, float roll);
// The cars a random customer may bring (0x44f98d): those the skill allows. Original: the original game's own cars only
// (original_vehicle); Enhanced: every installed vehicle (the player's own, bikes, the 2002-2010 cars), Santa's Sleigh
// only in December. Enhanced picks from it with pick_vehicle (each type and set its share).
std::vector<const CarInfo*> random_job_pool(const std::vector<CarInfo>& cars, int skill, bool enhanced, bool december);
// The cars the Auction may put on the block (before a sale day's theme): the same, Santa's Sleigh any time in Enhanced.
std::vector<const CarInfo*> auction_pool(const std::vector<CarInfo>& cars, int skill, bool enhanced);
// M6: may the vehicle come up by itself (random jobs, auctions) for this mechanic? Its car.json "unlock": "" always,
// "secret" never (only a story or reward hands it out), else a goal (styleunlock.h) met or an unlock key held.
// G3: a vehicle with months set comes up by itself only in those months (month 0: unknown, always).
bool vehicle_in_season(const CarInfo& c, int month);
bool vehicle_open(const CarInfo& c, const Mechanic& m);
// Shop growth U1: vehicles with no car.json unlock that still wait for a rank or a finished chapter (goal ids as above).
struct ProgressVehicle {
    std::string folder, name, goal;
};
const std::vector<ProgressVehicle>& progress_vehicles();
const std::string& vehicle_progress_goal(const std::string& folder);
// The goals offered in the Car Editor's Unlock setting (styleunlock.h ids), and what each asks.
const std::vector<std::string>& vehicle_unlock_goals();
std::string vehicle_unlock_text(const std::string& unlock);
// Which car: any installed car, the mechanic's unowned models first. -1 if there are none. With a kind_roll (0-1)
// the types and sets take their shares as in random jobs (pick_vehicle: bikes 1 in 4, the 2000s cars 6 car picks
// in 10), so the 2002-2010 cars don't crowd out the originals; without one (-1) any of them, evenly.
int pick_reward_car(const std::vector<CarInfo>& cars, const Mechanic& m, float roll, float kind_roll = -1.0f);
// The car as it arrives: every stock part, factory parts only, each part's wear rolled between rough and decent
// (never a total wreck); about 1 in 200 arrive fully repaired.
void reward_condition(Auto& car, const std::function<float()>& rnd);
// Aged paint (Enhanced, OwnedCar.worn): a car's paint looks like its parts. Fully repaired = fresh, then worn,
// weathered, and rusty below an average of yellow-ish.
int worn_for_condition(const Auto& car);
// A random customer's car as it comes in: mostly fresh, 8% worn, 5% weathered, 2% rusty (barn finds).
int random_arrival_worn(float roll, float winter = 0);  // winter: the lot's season_snow (B4: more salt rust)
// What selling with aged paint does to the price (Enhanced): fresh 1, worn 0.96, weathered 0.92, rusty 0.88. Tuned with
// the flip sim so a repainted flip earns what it did before and an unpainted one about half.
float paint_value_factor(int worn);

// Job extras (Enhanced): none at Learning and Novice, sometimes one at Handy, one or two at Expert, two or three at
// Mekada. Each adds to the fee and a sentence to the request ("Oh, and my kid wants the Flames sticker on the
// Hood."). Deadlines pay a tip instead of being required.
// A bike customer's words for an upgrade extra: loud pipes, the bobber look, a track day, chrome, a long ride.
std::string bike_upgrade_line(const std::string& part, const std::function<float()>& rnd);
std::string offroad_upgrade_line(const std::string& part, const std::string& noun, const std::function<float()>& rnd);
// say (Enhanced customer talk): the wish in the customer's own words, from its kind ("decal", "paint", "upgrade",
// "remove", "rusty", "wheels", "hp", "handling", "deadline"), slots and the old line; empty keeps the old line.
// count >= 0 asks for exactly that many wishes (a phone call's one more), whatever the skill.
using ExtraSay = std::function<std::string(const std::string& kind, const std::map<std::string, std::string>& slots,
                                           const std::string& line)>;
void add_extras(Job& job, const CarDef& def, const std::vector<DecalDef>& decals, int skill, const std::function<float()>& rnd,
                const ExtraSay& say = {}, int count = -1);
// Parts to put on the car before it comes in (the ones a "take it off" extra asks about).
void extras_setup(const Job& job, Auto& car);
// One extra as the job card lists it ("Paint the whole car Black, Satin, with Flames").
std::string extra_text(const Job::Extra& e, const CarDef& def, const std::vector<DecalDef>& decals);
bool extra_done(const Job::Extra& e, const Job& job, const Auto& car, const Mechanic& m);
bool extras_done(const Job& job, const Auto& car, const Mechanic& m);
// The tip earned on time (0 when late or none asked).
float extras_tip(const Job& job, int seconds_on_job);
// Option C: a deadline with a tip on it was missed (Off has no deadlines, so never).
bool missed_deadline(const Job& job, int seconds_on_job);
// Enhanced dyno: a horsepower ask the car's current dyno sheet proves (dyno.h) earns a tip on top: a quarter of that
// extra's pay, at least $40. 0 without a current sheet or when the sheet falls short.
float dyno_tip(const Job& job, const DynoSheet& sheet, const Perf& now);
// The extras in short, for the job box ("Extras: Flames sticker on the Hood; Fit the Spotlights."), or "".
std::string extras_list(const Job& job, const CarDef& def, const std::vector<DecalDef>& decals);
// One line per extra for the Job Help box, each with "done" or "still to do"; "" when there are none.
std::string extras_status(const Job& job, const Auto* car, const Mechanic& m, const CarDef& def, const std::vector<DecalDef>& decals);

// Bookkeeping when a job is paid (both modes; only Enhanced reads it). roll: [0, 1).
// A special customer counts like a random one (special = true).
void count_job(Mechanic& m, bool random_job, float roll, bool special = false);

// Enhanced parts kit: cars from an older save (or made while the kit was off) lack the kit's stock parts
// (radiator, brakes ...); each such car gets the missing ones fitted in perfect condition, once (OwnedCar.kit).
// def_of gives the car model's part list as the game loads it now (nullptr if unknown); cars whose model has
// no kit are left alone. Returns the number of cars changed.
int give_kit_parts(Mechanic& m, const std::function<const CarDef*(int car_id)>& def_of);

}  // namespace gh
