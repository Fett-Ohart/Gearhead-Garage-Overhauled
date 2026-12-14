// Enhanced trades (Fett's picks T1-T5, K1-K5, X3, X4, R1, R2): now and then a random customer offers a used part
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

// What the trade is: one used part (K1), a set of four tires or rims (K2), a pack of decals (K4) or a can of a
// trade-only color nobody sells (K5).
enum class Kind { part, set, decal, paint };

// A trade-only color the player doesn't have yet (K5), and a decal pack the catalog sells (K4).
struct PaintGood { std::string key, name; };
struct DecalGood { int id = -1; std::string name; float price = 0; int copies = 1; };

// Everything a customer might bring. skill: the mechanic's level (0..4); aftermarket parts get pricier with it (K3).
struct Goods {
    std::vector<Candidate> cars;
    int skill = 0;
    std::vector<PaintGood> paints;
    std::vector<DecalGood> decals;
    std::string only;  // tests and screenshots (GH_TRADE=set|decal|paint|part): only that kind
};

constexpr float kPaintWorth = 200;  // what a trade-only color counts as (K5)

struct Offer {
    Kind kind = Kind::part;
    std::vector<int> part_ids;  // a set: all four (part_id is the first)
    std::string paint_key;      // a color: its ExtraPaint key
    int decal_id = -1, copies = 0;
    int car_id = -1, part_id = -1;
    int cond = 2, told_cond = 2;  // 1 Poor .. 3 Excellent; told_cond is what they say (X4: a shifty one may oversell)
    float wiggle = 0;
    float worth = 0;      // what the part is worth in the condition they say
    float new_price = 0;  // in the catalog, new
    float scrap = 0;      // what the junkyard would pay for it
    float fee = 0;        // the cash-only choice
    float cash = 0;       // the cash that comes with the trade (T3)
    bool owned = false;
    std::string part, car;  // part: what the lines call it ("Whitewall Tire", "set of four Chrome Rims", "can of ...")
    OwnedPart owned_part() const;  // the part as it goes into the Parts Bin (its true condition)
    int bin_parts() const;         // how many parts it puts in a Parts Bin
};

// R1/R2 are the caller's: random jobs only, Enhanced only. due(): this pickup offers a trade.
bool due(float roll);
// The offer, or nothing when no part fits the fee (too cheap or too valuable for this job).
std::optional<Offer> make(const Goods& goods, float fee, Regard regard, bool shifty, const Rng& rnd);
std::optional<Offer> make(const std::vector<Candidate>& pool, float fee, Regard regard, bool shifty, const Rng& rnd);
// The aftermarket rule (K3): a custom part this mechanic may be offered (no unlock-key parts, price by skill).
bool aftermarket_ok(const PartDef& d, int skill);
// K2: the set name of a wheel-corner part ("Front Left Whitewall Tire" -> "Whitewall Tire"), "" when it isn't one.
std::string set_name(const std::string& part_name);
// Condition words for the box: "Poor", "Good", "Excellent".
const char* cond_word(int cond);
// The box's value line (T4): what it is, its condition, what fits, new price and scrap value.
std::string value_text(const Offer& o);
// Takes the trade: the cash and the goods (parts into their model's Parts Bin, decals, the color). false when that
// bin is full (T5).
bool take(Mechanic& m, const Offer& o);
bool bin_has_room(const Mechanic& m, int car_id, int parts = 1);

// Rare chassis (C1-C5): very rarely a regular offers a junked rolling chassis of a pricey vehicle instead of the
// whole fee: the body shell and wheels, rough, everything else missing. Earned, not rolled (C2): from Handy up, a
// customer with 5 or more jobs done, at most once every 40 jobs. Restored to 100% it earns Phoenix (C5).
constexpr float kChassisChance = 0.15f;  // of pickups where one is earned
constexpr int kChassisGap = 40;          // jobs between two chassis offers
constexpr int kChassisRegular = 5;       // jobs the customer has had from you
bool chassis_earned(int skill, int regular_jobs, int jobs_now, int last_chassis);
// The parts a chassis arrives with: body panels (no glass, seats or lights) and the wheels.
bool chassis_keeps(const PartDef& d);
struct Chassis {
    int car_id = -1;
    std::string car;
    float worth_done = 0;  // every stock part at 100%
    float parts_new = 0;   // the missing stock parts, new from the catalog
    float fee = 0;
};
// stock: the parts a stock car of that model has fitted (Auto(def).fitted()).
Chassis chassis_estimate(const CarDef& def, const std::vector<int>& stock, float fee);
// C3: the pricier vehicles: the top third of these estimates by worth, one at random (nullopt when none).
std::optional<Chassis> pick_chassis(const std::vector<Chassis>& options, const Rng& rnd);
// C4: the box's line: what it is, roughly what it's worth done and what the parts cost.
std::string chassis_text(const Chassis& c);

}  // namespace gh::trades
