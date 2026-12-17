// Enhanced money balance (economy pick page, Dec 14): what a job pays for its labor (I1, I2), the Owner-mode money
// dial (T4), shop supplies on every job (X2), equipment upkeep (X3), the Mekada certification fee (W2) and the
// weekly money sheet in Records (B3). Original mode never calls any of this. The numbers live in one Tuning so the
// career bot (tools/careerbot.cpp) and the money curve test (tests/test_economy.inc) check the same game.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "cardef.h"
#include "jobs.h"

#include "mechanic.h"

namespace gh::econ {

struct Tuning {
    // I2: labor in dollars per hour of bench work, by rank (Rookie .. Mekada). I1: the top rank earns about 1.4x
    // the bottom; higher ranks earn more mostly through bigger jobs and rarer vehicles.
    float rate[5] = {11700, 12750, 15000, 16000, 17500};
    float part_secs = 13, bolt_secs = 1.5f;  // bench time: a part, a bolt (the original story plays in about an hour)
    float min_labor = 20;                    // the smallest job still pays this for its labor
    // T4: Owner mode earns less and pays more.
    // Option C (Dec 17): Owner bills eased as the base went up, so Owner stays near where it was (careless: ~1 in 4 fail).
    float owner_pay = 0.9f, owner_bills = 1.0f;
    // X2: shop supplies, a share of every fee.
    float supplies = 0.04f;
    // X1: power and rent, every week, by rank; each extra bay adds; each piece of equipment adds power.
    // Economy audit F4 (Dec 17): about 3x, so bills are 6-10% of a week's income instead of 2%; each hire adds
    // insurance and tools to the rent.
    // Option C (Dec 17): 1.2x again, so a careless Standard shop can go under too (aim: about 1 in 6 careless players).
    int power[5] = {144, 198, 270, 360, 450}, rent[5] = {576, 828, 1188, 1620, 2070};
    int power_bay = 162, rent_bay = 504, power_equip = 45;
    int crew_week = 75;
    // W2: the Mekada test's fee, paid once. Handy and Expert still ask for cash in hand (career.cpp).
    float mekada_fee = 25000;
    // Option C: a comeback costs a goodwill refund of the first bill; a missed deadline knocks some off the fee.
    float comeback_refund = 0.2f, late_cut = 0.1f;
    float hold_handy = 10000, hold_expert = 25000;
    // W3: the price list. Bays 2, 3 and 4.
    int bay_price[3] = {10000, 22000, 40000};
};
Tuning& tuning();

// I2: the labor part of a job's fee for this many parts and bolts at this rank.
float labor(int parts, int bolts, int skill);
// T4: a fee in Owner mode.
float owner_pay(bool owner, float fee);
// "$25,000" (whole dollars, a minus sign for less than zero).
std::string dollars(float v);

// X2: the supplies a job uses, taken from its fee (whole dollars, at least $1 on any paid job).
float supplies(float fee);

// X3: equipment owned (Mechanic::unlocks "equip:<id>") and its monthly service.
struct Upkeep { std::string id, name; int cost = 0; };
std::vector<Upkeep> upkeep(const Mechanic& m);
int upkeep_total(const Mechanic& m);
int equipment_count(const Mechanic& m);

// W2: the Mekada test asks for a fee instead of $100,000 held. Paid = stats "mekada_fee" set.
bool mekada_fee_paid(const Mechanic& m);
bool pay_mekada_fee(Mechanic& m);  // false when the cash isn't there
// F5: Owner mode pays a quarter now and the rest in three weekly payments (bills.cpp, on rent day).
float mekada_due_now(const Mechanic& m);
std::string mekada_fee_text(const Mechanic& m);  // "$25,000" or "$25,000: $6,250 now and three weekly payments of $6,250"

// R1 comebacks: a part you rebuilt (repaired instead of fitting new, junkyard finds included) can give out within a
// few weeks. The customer brings the car back and you fix it for free; a clean redo keeps them happy.
struct Comeback {
    int car_id = -1, part = -1;
    std::string part_name;
    int due_day = 0;
    float fee = 0;  // the first job's fee (option C: the goodwill refund is a share of it)
    std::vector<std::string> images;  // the customer's faces, as on the first job
};
void note_repair(Mechanic& m, int part);  // a part repaired in the workshop (cleared when a job is paid)
// A paid random job is done: maybe one of its rebuilt parts will come back. roll, roll2: 0..1. Returns true when one
// was set up (nothing is said yet: it's a surprise).
bool after_job(Mechanic& m, const Job& j, const CarDef& def, float roll, float roll2);
float comeback_chance(const Mechanic& m, int rebuilt_parts);
// The oldest comeback that is due today, taken off the list.
std::optional<Comeback> take_due(Mechanic& m);
// The free job for it: the part worn out again, no fee, the customer's words.
Job comeback_job(const Comeback& c, const CarDef& def, float roll);
bool is_comeback(const Job& j);

// B3: the weekly In and Out sheet. book() adds to this week's line (positive in, negative out); the rest of the
// week's change in cash shows as "Other". Keeps the last 8 weeks.
namespace line {
constexpr const char* jobs = "Jobs";
constexpr const char* tips = "Tips and Rewards";
constexpr const char* crew = "Crew Jobs (Your Share)";
constexpr const char* sales = "Sales";
constexpr const char* hauling = "Hauling";
constexpr const char* shops = "Extra Shops";
constexpr const char* shows = "Car Shows";
constexpr const char* parts = "Parts Bought";
constexpr const char* crew_parts = "Crew Parts";
constexpr const char* bills = "Power and Rent";
constexpr const char* supplies = "Shop Supplies";
constexpr const char* upkeep = "Equipment Service";
constexpr const char* shop = "Shop Building";
constexpr const char* cars = "Vehicles Bought";
constexpr const char* other = "Other";
}  // namespace line
void book(Mechanic& m, const char* what, float amount);
struct WeekSheet {
    int week = 0;  // 1-based game week
    std::vector<std::pair<std::string, float>> in, out;  // biggest first
    float net = 0;
};
// This week first, then up to 7 earlier ones.
std::vector<WeekSheet> sheets(const Mechanic& m);

}  // namespace gh::econ
