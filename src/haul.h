// Enhanced hauling (semis thread, Fett's hauling picks): hired drivers run your own semis and trailers on loads from
// the Haul Board. Drivers are gh::Staff with role driver (hidden skill, honesty, loyalty, base pay per load plus a
// share); what they haul lives here, in Mechanic::haul (json), keyed by staff id and the rig's career number.
// Loads need the matching trailer type (C1), come as short, medium and long runs paying about $1k, $2k and $3k net
// (C2), drivers pick the best one on their own unless the player picks (C3), rush, fragile, holiday and fleet loads
// show up now and then (C4, C5), the rig's condition decides delays and breakdowns (D1, D3), and a rig comes back with
// wear to fix (D2). One rig out per heavy bay (F1). A week's losses are capped (E3). main.cpp draws the board and
// the report and builds the cars; everything here is plain data so the tests can run it.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "mechanic.h"
#include "staff.h"

namespace gh::haul {

using Rng = std::function<float()>;  // 0..1

// Trailer types (C1): what a load needs. A semi trailer's folder decides its type (trailer_type).
// "van", "reefer", "flatbed", "step", "lowboy", "tanker", "bulk", "car", "livestock", "dump", "hopper"
std::string trailer_type(const std::string& folder);
// The types a trailer can also take (a reefer takes dry van freight, a step deck flatbed loads...). "any": the
// shipper's own trailer, for a rig with no trailer of yours hitched (the load pays 20% less).
bool takes(const std::string& trailer, const std::string& load_type);
// What a type is called on the board ("Dry van", "Reefer").
std::string type_label(const std::string& type);

enum class Run { short_run, medium, long_run };
const char* run_label(Run r);  // "Short", "Medium", "Long"

struct Load {
    int id = 0;
    std::string cargo;      // "Paper towels", "Frozen peas"
    std::string type;       // trailer type it needs
    std::string from, to;   // made-up towns
    Run run = Run::short_run;
    int days = 1;           // days on the road when it all goes well
    float pay = 0;          // gross: the driver's pay and fuel come out of it
    std::string kind;       // "" plain, "rush" (double if on time), "fragile" (hates a rough driver), "holiday", "fleet"
    int until = 0;          // game day it leaves the board
    std::string client;     // fleet loads: the fleet customer's name
    nlohmann::json to_json() const;
    static Load from_json(const nlohmann::json& j);
};

// A rig on the road.
struct Trip {
    std::string driver;     // staff id
    int rig = 0;            // the rig's career number (OwnedCar::career_num)
    int trailer = 0;        // the trailer's career number, 0 = the shipper's own trailer (before the Truck Yard)
    Load load;
    int left = 0;           // game day it left
    int due = 0;            // day it should be back
    int late = 0;           // days late so far
    float wear = 0;         // 0..1 how hard the run was on the rig (D2: worn parts on its return)
    bool broke_down = false;
    nlohmann::json to_json() const;
    static Trip from_json(const nlohmann::json& j);
};

// The loads on the board and the trips on the road.
std::vector<Load> board(const Mechanic& m);
void set_board(Mechanic& m, const std::vector<Load>& b);
std::vector<Trip> trips(const Mechanic& m);
void set_trips(Mechanic& m, const std::vector<Trip>& t);
bool on_road(const Mechanic& m, int career_num);  // the rig or trailer is out on a trip

// Hauling opens with Chapter 5 (F4), or in Sandbox.
bool open(const Mechanic& m);
// Rigs allowed on the road at once (F1): one per heavy bay, at least one.
int max_out(const Mechanic& m, int heavy_bays);
// The player picks every load (Settings switch, C3) instead of drivers taking the best one.
bool player_picks(const Mechanic& m);
void set_player_picks(Mechanic& m, bool on);

// A day's new loads for the board (0-3), old ones go. `month` the PC month (holiday loads in season, C4),
// `fleet` names of fleet customers with a standing weekly haul (C5); empty = the ones signed with you (fleet()).
void daily_board(Mechanic& m, int day, int month, const Rng& rnd, const std::vector<std::string>& fleet = {});

// C5 + G2 fleet customers: local businesses with their own trucks. Once your rigs have run a few loads, one now and
// then signs a standing weekly load (at most three at once). Their load pays well and waits on the board for three
// days; run it on time and they send one of their own semis to your shop for work (fleet_job_due: the next random
// job is a semi); twice late or left on the board and the contract ends.
struct FleetClient { const char* name; const char* town; const char* type; const char* cargo; };
const std::vector<FleetClient>& fleet_roster();
std::vector<std::string> fleet(const Mechanic& m);  // signed names, oldest first
// Once a week: maybe a new contract (after `loads_needed` loads home). Returns the news lines.
constexpr int kFleetLoadsNeeded = 6;
std::vector<std::string> weekly_fleet(Mechanic& m, int d, const Rng& rnd);
// G2: a fleet semi is waiting to come in for work; take_fleet_job uses it up and gives the client's name.
bool fleet_job_due(const Mechanic& m);
std::string take_fleet_job(Mechanic& m);

// What a run pays the shop: gross minus fuel minus the driver's base and share. `fuel_cut` 0..0.3 from upgrades
// (D4: fairing, side skirts).
struct Money { float gross = 0, fuel = 0, driver = 0, yours = 0; };
Money money(const Load& l, const Staff& d, float fuel_cut = 0, bool on_time = true);

// The best load on the board for this driver's rig and trailer type (C3): pay per day, longest runs for a sleeper
// (`sleeper`), -1 = none fits.
int best_load(const std::vector<Load>& b, const std::string& trailer, bool sleeper);

// Sends a rig out with a load (takes it off the board). With a dispatcher the pay moves by dispatch_pay. False when the load is gone or the driver is busy.
bool start(Mechanic& m, const std::string& driver, int rig, int trailer, int load_id, int day);

// What happened on the road today, for main to tell the player (one line each) and act on.
struct Event {
    enum class Kind { back, late, breakdown, weigh_fine, check_in } kind = Kind::back;
    std::string driver;
    int rig = 0;
    std::string text;
    float cash = 0;     // money in (+) or out (-) now
    float wear = 0;     // back: how worn the rig is (D2)
};
// One game day for every trip. `condition(rig)` 0..1 from the rig's worst brakes, tires, engine and lights (main
// works it out from the parts), `lights_ok(rig)` for weigh stations (G5).
// `fuel_cut(rig)` 0..0.3 (D4: a roof fairing on the rig, side skirts on its trailer). Check-ins (E2) and breakdown
// calls (D3) go on the driver's Staff::waiting; skipped ones get the driver's own answer the next day.
std::vector<Event> day(Mechanic& m, int d, const Rng& rnd, const std::function<float(int)>& condition,
                       const std::function<bool(int)>& lights_ok, const std::function<float(int)>& fuel_cut = {});
// Carries out a check-in answer (gh::staff::answer's effects) for that driver's trip: money now, days late, wear,
// extra pay, a dropped load. The event says what came of it.
Event settle(Mechanic& m, const std::string& driver, const nlohmann::json& effects, const Rng& rnd);
// D4: what a rig's and trailer's aero parts cut off fuel (part names on them).
float fuel_cut_for(const std::vector<std::string>& rig_parts, const std::vector<std::string>& trailer_parts);

// Road grime (P1 look 3): 0 clean .. 0.85 filthy. Runs dirty a rig and its trailer (longer and harder runs more),
// parked days slowly wash it off (rain), a trip in the workshop's wash bay (wash()) cleans it.
float grime(const Mechanic& m, int career_num);
void wash(Mechanic& m, int career_num);

// A3: the first load ever is yours to drive (once hauling is open, before any trip has run). first_load puts a short
// run together for the rig's trailer type; finish_first_load drives it: `stop` = pull in at the scale house to fix a
// light ($60) rather than chance a fine. The event's text is the trip summary, its cash the shop's money.
bool first_load_due(const Mechanic& m);
Load first_load(Mechanic& m, int d, const std::string& trailer, const Rng& rnd);
Event finish_first_load(Mechanic& m, const Load& l, bool stop, const Rng& rnd);

// Weekly report (E1): loads run, money in, fuel, wages, damage, a hint line per driver. Clears the week's tally.
struct Report {
    int loads = 0, late = 0, breakdowns = 0;
    float gross = 0, fuel = 0, wages = 0, repairs = 0, net = 0;
    std::vector<std::string> lines;  // one per driver: "Dale: Seems careful. 3 loads, all on time."
};
Report weekly(Mechanic& m, int d);
// E3: the most a week of hauling may lose.
constexpr float kWeekLossCap = 1500.0f;

// The driver for a rig, "" none.
std::string driver_of(const Mechanic& m, int rig);
void assign(Mechanic& m, const std::string& driver, int rig);

// Driver Help Wanted (B1): 0-2 replies a week once hauling is open, from the painted driver faces not yet on the
// payroll (`faces`: person id -> name). Mostly fair asks, sometimes far too much. Replies go stale after 10 days.
struct DriverAd { Staff who; int until = 0; };
std::vector<DriverAd> driver_ads(const Mechanic& m);
void set_driver_ads(Mechanic& m, const std::vector<DriverAd>& a);
void weekly_driver_ads(Mechanic& m, int day, const Rng& rnd, const std::vector<std::pair<std::string, std::string>>& faces);
// Puts reply k on the payroll as a driver. False when it's gone.
bool hire_driver(Mechanic& m, size_t k, int day);
// Lets a driver go (their trip, if any, comes home with the load dropped).
void fire_driver(Mechanic& m, const std::string& id);
std::vector<Staff*> drivers(Mechanic& m);
// The fair base pay per load for a driver (what a sensible one asks), plus share.
constexpr float kFairBase = 250.0f, kFairShare = 0.25f;

// B5: drivers rank up as they run loads (steps like crew, three steps a rank), and once a week the ambitious ones
// at Veteran or better may leave to buy their own rig, lifers retire after long service. Leavers go to the Former crew
// list; an owner-operator now and then sends a load your way (on the board, kind "friend"). Returns the news lines.
const char* driver_rank_name(int rank);  // "Rookie", "Driver", "Road Hand", "Veteran", "Million-Miler"
std::vector<std::string> weekly_people(Mechanic& m, int d, const Rng& rnd);

// F3: a dispatcher, once you own 3 or more rigs. They pick every driver's load, answer check-ins the day they come
// up, and are paid by the week. A good one finds better paying loads, a poor one books bad runs.
constexpr float kDispatcherWeek = 400.0f;
const Staff* dispatcher(const Mechanic& m);
std::vector<DriverAd> dispatcher_ads(const Mechanic& m);
// 0-1 replies a week while you own `rigs` >= 3 and have no dispatcher (from `faces`: person id -> name).
void weekly_dispatcher_ads(Mechanic& m, int d, int rigs, const Rng& rnd, const std::vector<std::pair<std::string, std::string>>& faces);
bool hire_dispatcher(Mechanic& m, size_t k, int d);
void fire_dispatcher(Mechanic& m, int d);
// How the dispatcher changes a load's pay: about +8% good, -10% poor, 0 without one.
float dispatch_pay(const Mechanic& m);

}  // namespace gh::haul
