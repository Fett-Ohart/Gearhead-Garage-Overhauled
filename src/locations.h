// Enhanced shop growth Phase 6: extra locations (X1, L1-L8, L10-L15). Up to three more shops across town that you
// never visit, each run by a hired manager. They open one at a time from Shop Plans (the second shop at Expert, the
// third at Mekada, the fourth once Chapter 2 is done), each with a bigger down payment, and only once the newest one
// has made a profit four weeks running. Every game week each shop sends a report to the office computer's Inbox; now
// and then a manager asks you to decide something (at most one question a week across all shops). Managers have
// hidden skill and honesty you learn from hints; you set their share of the profit, fire them, close or sell a shop.
// A shop's loss comes out of your cash (its bills are yours), capped each week. All shops together bring in at most
// about half of what your own bays earn in a week.
//
// The shops themselves are gh::sites entries of kind "shop" (sites.h, shared with the semis thread's store yards);
// their running state lives in Mechanic::crew["locs"][<site id>], manager replies in Mechanic::crew["mgr_ads"], and
// managers are Staff with role manager and location = the shop's index (0..2) in shops(). mechanic.h doesn't change.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "mechanic.h"
#include "sites.h"
#include "staff.h"

namespace gh::locs {

using Rng = std::function<float()>;  // 0..1

constexpr int kMaxShops = 3;
struct Tuning {
    int down[kMaxShops] = {25000, 60000, 120000};   // L10 down payments (economy audit F2: pays back in about 8 game weeks)
    int rank[kMaxShops] = {3, 4, 4};                // X1: Expert, Mekada, Mekada + Chapter 2 done
    int rent[kMaxShops] = {650, 1050, 1650};        // L10: rent and power a week, per shop (bigger part of town)
    int wages[kMaxShops] = {850, 1300, 1950};       // the shop's own crew, a week
    int gross[kMaxShops] = {5000, 7700, 11500};      // a week's takings at a good rating, before the town share
    int loss_cap[kMaxShops] = {1500, 2500, 4000};   // L6: the most one shop can lose you in a week
    float share[3] = {0.10f, 0.20f, 0.30f};         // L5: low, fair, generous share of the profit
    float town_cut = 0.15f;                         // L11: less per other extra shop you own
    float own_cap = 0.5f;                           // L13: all shops bring in at most this much of your own week
    float own_floor = 2500;                         // ... of at least this much
    float per_shop_cap = 3500;                      // F3: ... or this much a week per shop open, whichever is more
    int opening_weeks = 3;                          // F1: the opening budget covers rent and crew wages these first weeks
    int streak_needed = 4;                          // L12
    int under_weeks = 6;                            // L14: losing weeks in a row before a shop goes under
};
Tuning& tuning();

// A shop as the Shops program shows it.
struct Shop {
    sites::Site site;
    int index = 0;            // 0..2: second, third, fourth shop
    int paid = 0;             // the down payment
    int weeks = 0;            // weeks open with a manager
    float rating = 0.35f;     // 0..1 the shop's name in its part of town
    int streak = 0;           // profitable weeks in a row (L12)
    int losing = 0;           // losing weeks in a row (L14)
    int share_level = 1;      // 0 low, 1 fair, 2 generous (L5)
    bool closed = false;      // closed for a while by you (L7)
    std::string area;         // L15: the area manager's staff id when another shop's manager looks after this one
    float skimmed = 0;        // money the manager kept back (L4), never shown as such
    float total = 0;          // what the shop has made you, all told
    int last_checkin = 0;     // game day of its last question
};
std::vector<Shop> shops(const Mechanic& m);
int count(const Mechanic& m);
// The shop's manager (their own, or the area manager), nullptr when it has none.
Staff* manager(Mechanic& m, int index);
const Staff* manager(const Mechanic& m, int index);
// "Second Shop", "Third Shop", "Fourth Shop".
std::string ordinal_name(int index);
// The rating in words: "New in town", "Poor", "Fair", "Good", "Great".
std::string rating_word(float r);

// X1/L10/L12: the next shop. Its price, and what still holds it back ("" none: it can be bought now, cash aside).
struct Next { int index = -1; int price = 0; int rank = 0; std::string waiting; };
Next next(const Mechanic& m, bool has_pc, bool chapter2_done);
// Opens the next shop (pays the down payment): false when it can't be. The name comes from the town list.
bool open_next(Mechanic& m, int day, bool has_pc, bool chapter2_done);

// L7: what selling would bring (most of what you paid, more with a good rating), and selling it: its yard goes too
// (semis thread H2), its manager is let go. Returns the money.
int sell_value(const Mechanic& m, int index);
int sell(Mechanic& m, int index, int day);
// L7: closed for a while (rent only, no takings) or open again.
void set_closed(Mechanic& m, int index, bool closed);
void set_share(Mechanic& m, int index, int level);

// L1: manager replies (sometimes none, sometimes asking far too much), for shops without a manager.
struct Ad {
    Staff who;
    int ask = 0;              // dollars a week
    int until = 0;            // game day the reply goes stale
    std::string line;         // the ad's own words: hints at skill and honesty, never numbers
};
std::vector<Ad> ads(const Mechanic& m);
// A manager's fair weekly base for a skill (what a sensible one asks).
int fair_base(float skill);
// faces: the painted manager roster (people.json role "manager"): id and name, each used once per career first.
struct Face { std::string id, name; };
void weekly_ads(Mechanic& m, int day, const Rng& rnd, const std::vector<Face>& faces = {});
// Hires reply `id` to run shop `index`; false when that shop has a manager of its own or the reply is gone.
bool hire(Mechanic& m, const std::string& id, int index, int day);
// L1: a lifer from your own crew (Handy or better, a month in) can be promoted to run a shop: a known quantity.
std::vector<const Staff*> promotable(const Mechanic& m);
bool promote(Mechanic& m, const std::string& id, int index, int day);
// L4: fires the shop's manager (an area manager leaves both shops). The shop sits closed until a new one comes.
// Returns true when they were caught skimming (the Caught Red-Handed badge).
bool fire(Mechanic& m, int index, int day);
// L15: an area manager: a trusted manager of another shop (two months in, loyal) also runs this one, for more pay.
std::vector<const Staff*> area_candidates(const Mechanic& m, int index);
bool make_area(Mechanic& m, const std::string& id, int index);

// L3: a question waiting for an answer at this shop (nullptr none).
const StaffDecision* question(const Mechanic& m, int index);
// Answers it: what happens is in the returned line ("" when there was nothing to answer).
std::string answer(Mechanic& m, int index, int choice, int day);

// L2: a week's report, kept for the Shops program (newest first, the last 6).
struct Report {
    int week = 0;
    int jobs = 0;
    int takings = 0, bills = 0, crew = 0, manager = 0;
    int net = 0, yours = 0;
    float rating = 0;
    std::string voice;               // one line in the manager's own words
    std::vector<std::string> notes;  // warning signs, crew news, a visitor
};
std::vector<Report> reports(const Mechanic& m, int index);
std::string report_text(const Shop& s, const Report& r, const std::string& manager_name);

// One game week for every shop. own_week: what your own bays brought in (L13). Returns mail to send: from, subject,
// body. cash_out: losses the caller must take from the cash (through bills::charge, L6); cash_in is already added.
struct Mail { std::string from, subject, body; };
struct Week {
    std::vector<Mail> mail;
    float cash_in = 0, cash_out = 0;
    int questions = 0;
    std::vector<std::string> news;   // one-line news for the Shop Floor box (a shop went under, a manager left)
};
Week weekly(Mechanic& m, int day, float own_week, bool owner, const Rng& rnd);

// L14: the bank's last chance sells your newest shop first (before your bays). Returns the money, 0 when none.
int sell_newest(Mechanic& m, int day);
// Standard mode going broke: the shops go with the rest (managers let go).
void lose_all(Mechanic& m);

// The wall map pin text for each shop ("Cedar Falls Garage: Good, $1,240 last week").
std::vector<std::string> pins(const Mechanic& m);

}  // namespace gh::locs
