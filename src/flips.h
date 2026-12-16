// Enhanced shop growth Phase 4: crew flips (F1-F8). You give a hire a budget; they buy a rough project car
// (auction or junkyard), fix it in their spare time (only while their bay has no customer job, so a busy shop slows
// flips) and you OK the sale. Real risk: some cars hide trouble (a money pit), a few turn out better than they
// looked (a big score); the hire drops hints as they work, never odds. Quick flips fix the looks, full flips the
// lot. The hire gets their share of a profit and none of a loss. Some offer to buy their flip themselves (F8);
// good flippers grow restless (F7). State lives in Mechanic::crew["flips"]; main picks the cars and pays.
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "mechanic.h"

namespace gh::flips {

using Rng = std::function<float()>;  // 0..1

enum class State { working, needs_ok, ready };
struct Flip {
    std::string staff;          // the hire's id
    std::string folder, name;   // the car
    bool full = false;          // a full restoration (slower, more upside) or a quick flip (looks only)
    float budget = 0, paid = 0, parts = 0;
    float worth = 0;            // what it sells for done right (the hire's guess is near it)
    float need = 0, done = 0;   // seconds of spare-time work
    int trouble = 0;            // hidden: -1 a money pit, +1 a gem, 0 neither
    bool found = false;         // the hidden trouble showed up (at a third of the work)
    float extra = 0;            // money pit: more parts, asked for when it goes over budget
    float offer = 0;            // F8: the hire offers this to keep it (0 none)
    State state = State::working;
    int day = 0;
    std::string hint;           // the hire's latest word on it
};
std::vector<Flip> all(const Mechanic& m);
std::optional<Flip> of(const Mechanic& m, const std::string& staff);

constexpr float kBudgets[] = {2000, 5000, 10000, 20000};

// A car the hire could buy: what it costs rough and what it would be worth done (every stock part at 100%).
struct Candidate { std::string folder, name; float worth_done = 0; };
// What a rough one costs to buy, for this hire's eye (skill 0..1 finds better deals).
float buy_price(float worth_done, float skill, float roll);
// The hire picks a car within the budget (price plus expected parts); a skilled one finds the better deal.
// Takes the price off your cash. false when nothing fits the budget or the cash isn't there.
bool start(Mechanic& m, const std::string& staff, float budget, bool full, const std::vector<Candidate>& offered, int day, const Rng& rnd);

// One second of shop time for a hire with nothing in their bay. Returns news lines (hints, ready, asks).
std::vector<std::string> tick(Mechanic& m, const std::string& staff, float seconds, const Rng& rnd);
// The money pit went over budget: pay the extra (true, if the cash is there) and work goes on.
bool approve(Mechanic& m, const std::string& staff);

// Selling: on the market when ready (or as it stands, for less), or to the hire at their offer.
struct Sale { float price = 0, profit = 0, theirs = 0; std::string name, line; bool big_score = false, money_pit = false; };
Sale sell(Mechanic& m, const std::string& staff, bool to_them, const Rng& rnd);
// What selling now would roughly bring (as-is before it's ready).
float as_is(const Flip& f);
// Progress 0..1.
float progress(const Flip& f);

// F7: big scores this hire has had (restless flippers move on more often).
int scores(const Mechanic& m, const std::string& staff);
// StoreRoom: what the plan still has to buy in parts (0 when the parts are all in).
float parts_left(const Flip& f);
// StoreRoom: you OK'd the hire using shelf spares worth this much: they count as parts already in, so the hire
// buys that much less. Capped at parts_left. Returns what was counted.
float use_spares(Mechanic& m, const std::string& staff, float value);
// The hire left: their flip is sold as it stands (your money back, less).
void drop(Mechanic& m, const std::string& staff);

}  // namespace gh::flips
