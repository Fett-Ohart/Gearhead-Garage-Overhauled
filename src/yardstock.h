// Enhanced JunkYard stock (Fett's picks J3, J12, V4): the yard is rows of wrecks of any make and type, not shelves
// for the workshop car's model. Each wreck keeps only the parts nobody has pulled yet. The yard restocks every few
// paid jobs: the most picked-over wrecks go to the crusher and new ones roll in with a "new" tag. Some days there
// is no wreck of the model you need. Original mode keeps the original shelves (junkyard.h, PartsBank.yard).
#pragma once

#include <functional>
#include <vector>

#include "cardef.h"
#include "mechanic.h"
#include "sellpile.h"

namespace gh::yardstock {

using sellpile::DefFor;

inline constexpr int kRows = 4, kPerRow = 6, kSlots = kRows * kPerRow;
inline constexpr int kStartWrecks = 16;   // a new career's yard
inline constexpr int kRestockJobs = 3;    // paid jobs between restocks
inline constexpr float kPartOdds = 0.45f; // each stock part is still on a new wreck
// A new wreck is one of the models the player owns (wanted) this often, so the yard is worth a visit without
// ever being sure to have yours.
inline constexpr float kWantedOdds = 0.10f;  // a light lean to your own models: never a sure thing (Fett, Dec 14)

using Rnd = std::function<float()>;

// A new wreck of the vehicle: each stock (non-custom) part kPartOdds of being there, worn rough (condition 0..2).
YardWreck make_wreck(const CarDef& def, const Rnd& rnd, bool barn = false);
// The first free slot, or -1 when the rows are full.
int free_slot(const Mechanic& m);
// Puts new wrecks of vehicles picked from pool (pick_vehicle shares; kWantedOdds one of wanted) into free slots. Returns how many came in.
int bring_in(Mechanic& m, const std::vector<const CarInfo*>& pool, const DefFor& def, int count, const Rnd& rnd,
             const std::vector<int>& wanted = {});
// On entering the yard: an empty yard fills (kStartWrecks); after kRestockJobs paid jobs, 2-3 of the most picked-over
// wrecks leave and 2-4 come in (yard_stamp + 1). Returns how many wrecks came in.
int restock(Mechanic& m, const std::vector<const CarInfo*>& pool, const DefFor& def, const Rnd& rnd,
            const std::vector<int>& wanted = {});
// J6 JunkYard days, rolled at each restock (Mechanic.yard_day): about 1 in 3 restocks is a theme day.
enum class YardDay { none, half_price, body, engine, barn };
inline constexpr float kDayOdds = 0.34f;
YardDay roll_day(float roll, float theme);
const char* day_name(YardDay d);  // "Half-Price Day", "" on an ordinary day
// What the yard asks today for a part of the region (Region as int: 1 engine, 2 body, 3 running gear).
float day_rate(YardDay d, int region);
// J7 rare finds: now and then a wreck still has one of its model's pricey aftermarket parts (cost $1,000 or more,
// so the keep? check in sellpile.h always protects it). Barn find days bring more of them, all rough.
inline constexpr float kRareOdds = 0.04f, kBarnRareOdds = 0.25f, kRareMinCost = 1000.0f;
bool add_rare_part(YardWreck& w, const CarDef& def, const Rnd& rnd);

// J3: the calendar's restock days (cal::weekday 1 and 4, Mondays and Thursdays): main marks the yard due.
bool restock_day(int day);

// O1 pull it yourself: the player turns the part's bolts off the wreck with the Air Ratchet for kPullRate of the
// yard's price. A bolt may be seized (kSeizedTurns turns); a seized bolt can snap (once a pull), which knocks the
// part down a grade. Barn find wrecks (rare) are rustier.
inline constexpr float kPullRate = 0.55f, kSeizeOdds = 0.15f, kSeizeRustyOdds = 0.3f, kSnapOdds = 0.12f;
inline constexpr int kSeizedTurns = 3;
float pull_price(float yard_price);  // whole dollars, at least $1
struct Pull {
    size_t wreck = 0, part = 0;
    int id = -1, bolts = 0;
    uint32_t out = 0, seized = 0, tried = 0;
    int turns[32] = {};
    bool snapped = false;
    float price = 0;
    bool on() const { return id >= 0; }
    bool done() const { return bolts > 0 && out == (bolts >= 32 ? 0xffffffffu : ((1u << bolts) - 1)); }
};
Pull start_pull(const YardWreck& w, size_t part, int bolts, float price, const Rnd& rnd);
enum class Turn { out, stuck, snapped, none };
// One turn of the ratchet on bolt b: out (it came off, also after a snap), stuck (seized, try again), none.
Turn turn_bolt(Pull& p, int b, const Rnd& rnd);

// Wrecks with a "new" tag (came in with the latest restock the player hasn't walked the yard after).
int new_count(const Mechanic& m);
bool is_new(const Mechanic& m, const YardWreck& w);
// Indexes into m.wrecks of the model's wrecks, by slot.
std::vector<size_t> wrecks_of(const Mechanic& m, int car_id);
// Indexes into m.wrecks by slot (row order).
std::vector<size_t> by_slot(const Mechanic& m);
// Takes a part off a wreck (the wreck stays, picked over). Returns it; id -1 if there is none.
OwnedPart take(Mechanic& m, size_t wreck, size_t part);

}  // namespace gh::yardstock
