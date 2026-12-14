// Enhanced shop growth (B1): more than one bay in the Workshop. Each bay holds its own car and its own job;
// you work whichever bay you stand in. The live job fields on Mechanic (job, random_job, job_start_*, job_paint...)
// always belong to the current bay; the other bays keep theirs in Mechanic::bay_jobs until you switch back.
// The UI draws the bay plates through these calls only, so any layout can restyle them.
#pragma once

#include <string>
#include <vector>

#include "mechanic.h"

namespace gh::bays {

constexpr int kMaxBays = 4;  // bay 1 plus up to three built on

enum class State { empty, working, done, late };

struct Info {
    std::string label;   // "Bay 1"
    State state = State::empty;
    int car_id = -1;     // the car on its floor, -1 none
    bool job = false;    // a customer's job is in it
    int job_id = -1;
};

// Bays the shop has (always 1 when Enhanced is off or in the Sandbox).
int count(const Mechanic& m, bool enhanced);
// The bay you are working in, 0-based.
int current(const Mechanic& m);
// What is in a bay. `late` says whether its job is past its deadline (the caller knows the job's rules).
Info info(const Mechanic& m, int bay, bool late = false);
// Steps into another bay: the current bay's car and job are parked, the chosen bay's become the live ones.
// Money spent on a parked job is remembered as an amount, so RESTART there refunds only that job.
// False when the bay is out of range or already current.
bool select(Mechanic& m, int bay, bool enhanced);
// Story jobs sitting in the other bays (so the same story customer isn't offered twice).
std::vector<int> held_jobs(const Mechanic& m);
// True when some other bay has no car in it.
bool other_bay_free(const Mechanic& m, bool enhanced);
// The first bay with nothing in it, or -1.
int free_bay(const Mechanic& m, bool enhanced);

// Building more bays (Shop Plans, G1/G3): the price of the next bay, 0 when the shop is as big as it gets.
// bays_now counts full bays only (full(m)); the bike side bay is priced on its own.
int build_price(int bays_now);
// The rank (Mechanic::skill) the next bay needs.
int build_rank(int bays_now);
// Adds a bay when there is cash and rank; false otherwise.
bool build(Mechanic& m);

// The bike side bay (G9): a cheaper, smaller bay that only takes bikes, ATVs and karts. One per shop, on top of
// the four full bays. Mechanic::bike_bay holds its index (-1 none).
constexpr int kBikeBayPrice = 6000;
constexpr int kBikeBayRank = 1;  // Novice
bool has_bike_bay(const Mechanic& m);
bool is_bike_bay(const Mechanic& m, int bay);
// Full-size bays (all bays less the bike bay).
int full(const Mechanic& m);
bool build_bike_bay(Mechanic& m);
// The vehicle types the bike bay takes (a kind_key: "bike", "atv", "kart").
bool fits_bike_bay(const std::string& kind_key);
// True when a vehicle of this type may sit in this bay.
bool fits(const Mechanic& m, int bay, const std::string& kind_key);
// What a bay fetches when it is sold off (half its build price).
float sell_value(const Mechanic& m, int bay);

// The file name part of a job car's paint ("job" in bay 1, "job2" in bay 2 ...).
std::string job_paint_name(const Mechanic& m, const OwnedCar& c);

}  // namespace gh::bays
