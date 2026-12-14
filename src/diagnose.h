// Diagnose jobs (Enhanced, gap check N5): the customer only knows the symptom ("squeals when I brake", "just
// clicks"). One part (two at the top skills) is bad but looks Good on the car; pulling it off shows what it
// really is. The clues: the symptom and where it seems to come from, Start Engine (a click, cranks without
// catching, a knock, a roar, or runs fine), the dyno (an engine fault costs horsepower), and Job Help hints that
// get clearer after wrong pulls or a while. Every wrong part pulled before the fault is found cuts the diagnosis
// pay (the first is free); the pickup line says how the hunt went.
//
// Everything lives in Job::diag (saved with the job):
//   {"faults": [{"part": id, "cond": 0, "sys": "brakes", "where": "the front left"}], "found": [ids],
//    "wrong": [ids], "way": [ids], "bonus": 85, "cands": 4, "hints": [h1, h2, h3], "listen": [lines]}
//   Twists: "mis" (a misleading symptom, mis_pull...: the words are about "told", the fault is elsewhere; two free
//   pulls, more pay), "guess" (what the customer is sure it is), "last_shop" (a part the last shop already replaced:
//   it comes in Excellent), "cold" (only acts up on the first Start Engine; "warmed" after it), "chain" (a chain
//   reaction: faults have roles root/middle/victim; only the victim is needed, a missed root brings a comeback),
//   "skill" (how much the customer and the shop tell you, by rank), "comeback" (the free redo).
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "autocar.h"
#include "cardef.h"
#include "jobs.h"
#include "talk.h"

namespace gh {
namespace diag {

using Rng = std::function<float()>;

// The system a stock part belongs to ("" none: trim, toys, frames): starter charging ignition fuel cooling engine
// exhaust brakes suspension steering wheels driveline body glass lights.
std::string system_of(const PartDef& d);
const std::vector<std::string>& systems();
// Where on the vehicle a part sits, from its name: "front left", "back right", "left", "front"... ("" none).
std::string side_of(const std::string& name);
// The customer's words for it: "the front left", "the left side", or the area ("under the hood", "underneath").
std::string where_words(const std::string& side, Region region, bool bike);

// Is this job a diagnose job?
inline bool is_diag(const Job& j) { return j.diag.is_object() && j.diag.contains("faults"); }

// How often a random job is a diagnose job, by skill (none at skill 0, while the player learns the shop).
float chance(int skill);

// Turns a fresh random job (make_random_job, before talk dresses it) into a diagnose job on this model: picks the
// fault(s), the arrival wear that hides them, the fee and the symptom in the customer's words (the job's first hint
// phase, which dress_job puts in the request). false (job untouched) when the model has no fair fault.
bool make(Job& job, const CarDef& def, int skill, const talk::Library& lib, talk::State& st, const talk::DressInput& in,
          const Rng& rnd);
// After dress_job: the Job Help hints and the Start Engine lines in this customer's words.
void dress(Job& job, const CarDef& def, const talk::Library& lib, talk::State& st, const talk::DressInput& in, const Rng& rnd);

// A part has come off the job car: a hidden fault shows its true condition (taken.condition) and the status
// line says so; any other part (not one in the way) counts as a wrong pull until every fault is found.
// Returns the status line ("" leave the workshop's own).
std::string on_pull(Job& job, FittedPart& taken, const CarDef& def);
bool all_found(const Job& job);       // every bad part, a chain's cause too
bool required_found(const Job& job);  // what the job needs (a chain's wrecked part); wrong pulls stop counting then
// Chain reactions: the part(s) that wrecked the one the customer noticed were found and fixed (true when no chain).
bool root_fixed(const Job& job, const Auto& car);
// The customer comes back (a chain whose cause was missed): the same car, everything to find again, no fee.
std::optional<Job> comeback(const Job& done, const talk::Library& lib, talk::State& st, const talk::DressInput& in, const Rng& rnd);
int wrong_pulls(const Job& job);
// Back to the start (RESTART from Job Help).
void reset(Job& job);

// Job Help: the hints open so far (the first always; the second after a wrong pull or 6 minutes; the third, which
// names the part, after three wrong pulls or 15 minutes).
std::vector<std::string> hints_now(const Job& job, int seconds_on_job);

// Start Engine while a fault is still hidden: what it does (any: use r, the pitch and the line). A fault that only
// acts up cold fails the first try of the job (count: this try counts; false for a look, like the dyno's check).
struct StartClue { bool any = false; EngineStart r = EngineStart::runs; float pitch = 1.0f; std::string line; };
StartClue start_clue(Job& job, unsigned roll, bool count = true);
// The dyno while an engine fault is hidden: horsepower times this (1 none).
float dyno_factor(const Job& job);

// How the hunt went, at pickup: "spot_on" (no paid wrong pulls), "ok", "fumble"; cut: the diagnosis pay lost.
struct Result { std::string grade; float cut = 0; int wrong = 0; };
Result result(const Job& job);
// The pickup line for it (talk category diag_<grade>), "" none.
std::string pickup_line(const Job& job, const talk::Library& lib, talk::State& st, const talk::DressInput& in, const Rng& rnd);

// A hard solve (Fett): Expert up, a chain or a misleading symptom, finished before the second hint opened, with no
// paid wrong pulls (and a chain's cause found). These, and a top-rank chain with no wrong part at all (sherlock), count
// for badges; a hard solve has a rare chance at a reward.
bool hard_solve(const Job& job, int seconds_on_job, const Auto* car);
bool sherlock(const Job& job, int seconds_on_job, const Auto* car);
// The reward for a hard solve (about 1 in 7): mostly a tip, now and then the "Shop Doctor" sticker pack or a color
// only this gives, rarely the title "The Car Whisperer" or a car. Each pack, color and title once; then tips.
struct Reward { std::string kind;  // "" none, tip, decal (key = unlock), paint (key), title (key), car
                std::string key; float cash = 0; };
Reward hard_reward(const Job& job, const std::vector<std::string>& unlocks, const std::vector<std::string>& paints,
                   const std::vector<std::string>& titles, float roll, float pick_roll);
constexpr const char* kWhispererTitle = "The Car Whisperer";

}  // namespace diag
}  // namespace gh
