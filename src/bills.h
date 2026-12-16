// Enhanced shop growth: the shop's bills (G7, G12-G15, G17, G20-G22, G24, G29). Power is due every game week and
// rent mid-week (economy X1, calendar.h), equipment service every shop month (X3). A bill is paid by itself when the cash is there; when it isn't, it waits:
// a late notice with a week's grace, then a late fee and the power cut, then the bank takes a lot car, then a
// bank meeting and, a month in, bankruptcy. Standard mode starts over (rank, badges and story kept; Hank's barn);
// Owner mode gets one last-chance loan per career, then the game is over. Never during Chapter 1 or mid-job.
// Original mode and the Sandbox have no bills.
#pragma once

#include <string>
#include <vector>

#include "mechanic.h"

namespace gh::bills {

struct Costs { int power = 0, rent = 0; };
// This week's power bill and rent for the shop as it stands (economy.h Tuning).
Costs costs(const Mechanic& m);

constexpr int kGraceDays = 7;        // after the late notice
constexpr int kSeizeDays = 21;       // the bank takes a lot car
constexpr int kMeetingDays = 28;     // the bank asks to see you
constexpr int kBrokeDays = 35;       // bankruptcy
constexpr float kLateFee = 0.10f;
constexpr float kLoanShare = 0.25f;  // of each fee while a last-chance loan is paid back

enum class Kind {
    paid,         // a bill paid by itself (no box, a line on the ledger)
    late_notice,  // G12
    late_fee,     // G13
    power_cut,    // G14
    power_back,
    paid_up,      // everything owed is paid
    seize_car,    // G17: main picks the car and sells it, then calls seized()
    bank_meeting, // G22
    fresh_start,  // G20 + G21 (Standard)
    last_chance,  // G29 (Owner, the first time)
    sell_off,     // Owner, after the last chance: main sells bays and cars to cover the debt, or ends the game (G24)
    game_over,    // G24: nothing left to sell
    loan_paid,
};
struct Event {
    Kind kind;
    std::string title, text;
    float amount = 0;
};

// Runs a game day: bills that fall due on it, and how far behind the shop is. `chapter1_done` and `mid_job` hold
// back the hard steps. Returns what happened, for boxes.
std::vector<Event> day(Mechanic& m, int day, bool chapter1_done, bool mid_job);
// Another bill due today (an extra shop's weekly loss, locations.h L6): paid when the cash is there, else owed like
// rent (late notice, grace, fee). Nothing in the Sandbox.
std::vector<Event> charge(Mechanic& m, int day, float amount, const std::string& what);
// Pays what is owed when the cash is there (call after money comes in).
std::vector<Event> settle(Mechanic& m);
// A job's fee came in: the part that goes to the last-chance loan, already taken from `fee`.
float on_fee(Mechanic& m, float& fee);
// The bank sold a lot car for this much (seize_car).
void seized(Mechanic& m, float value);
// Standard bankruptcy: what is lost (bays, cash, lot cars by the caller) and what is kept.
void fresh_start(Mechanic& m);
// Owner's last chance: the loan, and the newest extra shop sold (L14), or the newest bay when there is none.
void last_chance(Mechanic& m);
// Sells the newest built bay for half its price (call with another bay current); its own car goes to the lot and a
// customer's car leaves. Returns the money, 0 when only bay 1 is left.
float sell_newest_bay(Mechanic& m);
// After a sell-off: pays what is owed from the cash and clears the late steps. False when the cash doesn't cover it.
bool cover_debt(Mechanic& m);

bool power_on(const Mechanic& m);
float owed(const Mechanic& m);

}  // namespace gh::bills
