// Enhanced trades (Fett's picks T1-T5, K1, X3, X4, R1, R2): now and then a random customer offers a used part
// instead of some or all of the fee at pickup. The player always chooses: cash or the trade. A trade is worth
// about the cash it replaces, so a big part (a whole engine) only comes as the pay for a big job. Parts can be for
// any vehicle, also ones the player doesn't have yet (they wait in that model's Parts Bin, later the StoreRoom).
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "cardef.h"
#include "mechanic.h"

namespace gh::trades {

using Rng = std::function<float()>;

constexpr float kChance = 1.0f / 12.0f;  // of random jobs (T1)
constexpr int kBinRoom = 40;             // a model's Parts Bin with this many parts takes no more trades (T5)

// How the customer feels about the shop (X3): a regular who likes you gives a better trade, a grumpy one a worse one.
enum class Regard { better, normal, worse };

// A vehicle the part may be for. owned: the player has one (those come up three times as often).
struct Candidate {
    int car_id = -1;
    const CarDef* def = nullptr;
    bool owned = false;
};

struct Offer {
    int car_id = -1, part_id = -1;
    int cond = 2, told_cond = 2;  // 1 Poor .. 3 Excellent; told_cond is what they say (X4: a shifty one may oversell)
    float wiggle = 0;
    float worth = 0;      // what the part is worth in the condition they say
    float new_price = 0;  // in the catalog, new
    float scrap = 0;      // what the junkyard would pay for it
    float fee = 0;        // the cash-only choice
    float cash = 0;       // the cash that comes with the trade (T3)
    bool owned = false;
    std::string part, car;
    OwnedPart owned_part() const;  // the part as it goes into the Parts Bin (its true condition)
};

// R1/R2 are the caller's: random jobs only, Enhanced only. due(): this pickup offers a trade.
bool due(float roll);
// The offer, or nothing when no part fits the fee (too cheap or too valuable for this job).
std::optional<Offer> make(const std::vector<Candidate>& pool, float fee, Regard regard, bool shifty, const Rng& rnd);
// Condition words for the box: "Poor", "Good", "Excellent".
const char* cond_word(int cond);
// The box's value line (T4): what it is, its condition, what fits, new price and scrap value.
std::string value_text(const Offer& o);
// Takes the trade: the cash and the part (into its model's Parts Bin). false when that bin is full (T5).
bool take(Mechanic& m, const Offer& o);
bool bin_has_room(const Mechanic& m, int car_id);

}  // namespace gh::trades
