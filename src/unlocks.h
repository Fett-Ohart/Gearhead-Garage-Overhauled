// Enhanced shop growth Phase 5: the Owner-mode finish line and what it carries over (K1, K2, K4), titles for
// shop steps and secrets (U14), and the Collection page that lists every unlockable (U15).
// Carried-over rewards are looks and bragging rights only: once any career on this computer beats Owner mode (or
// reaches Grand Mekada), every career on it gets them, like the UI style unlocks.
#pragma once

#include <string>
#include <vector>

#include "mechanic.h"

namespace gh::unlocks {

// K1: Owner mode counts as beaten with the whole story, ~150 random jobs, 10 special or one-off customers met and
// a big garage (four full bays). The last chance (G29) may have been used on the way.
constexpr int kOwnerJobs = 150;
constexpr int kOwnerPeople = 10;
struct OwnerGoal {
    bool story = false, jobs = false, people = false, garage = false;
    int jobs_done = 0, people_met = 0;
    bool met() const { return story && jobs && people && garage; }
};
bool story_done(const Mechanic& m);  // every chapter (badges chapter_one .. king_of_the_road)
OwnerGoal owner_goal(const Mechanic& m, int people_met);
bool owner_beaten(const Mechanic& m);
// An Owner-mode career that has met the goal: marks it (stat owner_beaten) and gives the Proprietor title. True
// the first time only.
bool mark_owner_beaten(Mechanic& m, int people_met, const std::string& date);
// The line the Records stats show for an Owner career still on its way ("Owner goal: 3 of 4").
std::string owner_progress(const Mechanic& m, int people_met);

// K2 and K4 for every career on this computer.
struct Machine {
    bool owner = false;  // a career beat Owner mode
    bool grand = false;  // a career reached Grand Mekada
};
Machine machine(const std::vector<const Mechanic*>& all);
// What a career gets from the machine: titles (Proprietor, Grand Mekada) and the Owner's Gold paint.
// Returns the names of new things, for a note at sign-in.
std::vector<std::string> carry(Mechanic& m, const Machine& mc, const std::string& date);
// K4 within the career: Grand Mekada customers pay a little more.
float grand_fee_factor(const Mechanic& m);
constexpr const char* kOwnersGold = "owners_gold";

// U14: titles for shop steps, ranks and secrets, earned once and kept. Returns new titles (name).
std::vector<std::string> award_titles(Mechanic& m, const std::string& date);

// U15: the Collection page.
struct Item {
    std::string group, name;
    bool open = false;
    std::string hint;  // how to get it ("???" for secrets not found)
};
std::vector<Item> collection(const Mechanic& m, const Machine& mc);

}  // namespace gh::unlocks
