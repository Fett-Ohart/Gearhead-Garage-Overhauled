// Enhanced shop growth, Phase 2: hired mechanics (H1-H13, P1-P5, T2, N7, C1-C12). Help Wanted replies come in once a
// game week (sometimes none, sometimes one asking far too much), mostly rookies. A hire works one bay: when that bay
// is free they pull a random customer job in by themselves and work it while you are elsewhere; story, special and
// one-off customers always wait for you. They are paid a share of each fee, botch a repair now and then (less with
// rank and care), rank up with jobs, and the ambitious ones may move on. The state lives in Mechanic::crew (json)
// and Mechanic::staff (staff.h); main.cpp makes the jobs and cars.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "cardef.h"
#include "jobs.h"
#include "mechanic.h"
#include "staff.h"

namespace gh::crew {

using Rng = std::function<float()>;  // 0..1

// A Help Wanted reply: the person and what they ask (a share of each fee).
struct Ad {
    Staff who;
    float ask = 0.35f;
    int until = 0;        // game day the reply goes stale
    std::string source;   // "paper", "magazine", "word" (word of mouth)
};

std::vector<Ad> ads(const Mechanic& m);
void set_ads(Mechanic& m, const std::vector<Ad>& a);

// The fair share for a rank (what a sensible hire asks).
float fair_share(int rank);
// How many people the shop can have on the floor: one per bay past your own (a one-bay shop is just you).
int max_crew(const Mechanic& m);
std::vector<Staff*> crew(Mechanic& m);
Staff* in_bay(Mechanic& m, int bay);

// A new game week's replies (0-3, P1). `magazine` = the trade magazine ad is running (P3: better people, costs).
// `rating` 0..1 from the shop's record (P5 word of mouth), `winter` fewer replies (P4). Old replies go stale.
// own_people: the player's own made people marked for crew ads (Model Creator person maker): stem and name.
struct OwnPerson { std::string stem, name; };
// faces: the painted crew roster (people.json kind "crew", not the rare hires): each reply gets one not yet seen this
// career, a seasoned face for Handy and up, a rookie face below; made-up people once they run out.
struct Face { std::string id, name; bool seasoned = false; };
void weekly_ads(Mechanic& m, int day, bool magazine, float rating, bool winter, const Rng& rnd, const std::vector<OwnPerson>& own_people = {},
                const std::vector<Face>& faces = {});
constexpr float kMagazineCost = 120.0f;  // per week while the trade ad runs

// Hires ad k into the first bay with nobody in it (none: false). Shares above fair make them happy.
bool hire(Mechanic& m, size_t k, int day);
// Lets a hire go (their bay's job stays for you).
void fire(Mechanic& m, const std::string& id);

// A hire's job in a bay: seconds of work needed and done so far.
struct Work { std::string id; int bay = -1; float need = 0, done = 0, fee = 0; int redo = 0; };
Work work(const Mechanic& m, int bay);
void set_work(Mechanic& m, const Work& w);
void clear_work(Mechanic& m, int bay);
// Seconds a job with this fee takes a hire of this skill (rank and hidden skill).
// With the job's size known (parts and bolts to work), it goes by that: about the time you'd take, slower for rookies.
float job_seconds(const Staff& s, float fee, int parts = 0, int bolts = 0);

// One second of shop time: progress for every hire working a bay you're not at (player_bay: the bay you are
// working in the Workshop, -1 elsewhere). Returns the bays whose job is done or went wrong (botched: back to 40%).
struct Step { int bay; bool botched = false; float botch_cost = 0; };
std::vector<Step> tick(Mechanic& m, int player_bay, const Rng& rnd);
// Starts a hire's job in their bay (main made the job car): the fee sets how long it takes. The parts it needs are
// bought now, like on your own jobs (parts_cost comes off the cash).
struct JobSize { int parts = 0, bolts = 0; float cost = 0; };
void start_work(Mechanic& m, int bay, float fee, const JobSize& size = {});
// The parts a job needs, their bolts, and what they cost: new where missing, repair where worn (as on your own jobs).
JobSize job_size(const Job& j, const CarDef& def);
// The fee is in: the hire's share, the rest is yours. Counts the job, ranks them up, maybe a raise ask (C10).
struct Paid { float yours = 0, theirs = 0; bool ranked_up = false; bool asks_raise = false; std::string name; };
Paid job_paid(Mechanic& m, int bay, float fee);
// Once a week: loyalty from pay, and whether an ambitious high-rank hire moves on (C1, rare). Returns ids leaving.
std::vector<std::string> weekly(Mechanic& m, int day, const Rng& rnd);
// Lifers retire after long service (C12): ids retiring this week.
std::vector<std::string> retiring(Mechanic& m, int day);
// Takes a hire off the payroll and into the Former crew list (C6): "moved on", "retired", "let go".
void leave(Mechanic& m, const std::string& id, const std::string& why, int day);
struct Former { std::string name, person, why; int rank = 0, jobs = 0, day = 0; };
std::vector<Former> former(const Mechanic& m);
// After the shop lost bays (sold off, fresh start): hires in bays that are gone are let go.
void fit_bays(Mechanic& m);
// Rank names for crew (same ladder as the player's).
const char* rank_name(int rank);
// R9: a hire's rank with its step, like yours ("Novice II").
std::string rank_label(const Staff& s);

// The chance a hire botches a repair (N7): drops with rank, halved for "careful".
float botch_chance(const Staff& s);

}  // namespace gh::crew
