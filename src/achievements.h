// Achievements (Enhanced, not in the original): 108 badges, earned once per mechanic and kept with the date in
// Mechanic::dates ("badge:<id>"). Most are worked out from the save itself (jobs, cash, skill, the counts in
// Mechanic::stats), so an old save earns what it already proves the first time it is checked.
#pragma once

#include <string>
#include <vector>

namespace gh {

struct Mechanic;
struct Job;
struct Auto;
struct OwnedCar;

struct Badge {
    const char* id;
    const char* name;
    const char* goal;
    bool secret;  // shown as ??? until earned
    int tier;     // medal rim: 0 bronze, 1 silver, 2 gold, 3 Legend
};
const std::vector<Badge>& badges();  // in list order; Legend is last
constexpr int kLegendNeeds = 50;     // Legend needs badges 1-50 (the secret ones 51-55 are not needed)

// What the save alone can't tell.
struct BadgeFacts {
    const std::vector<Job>* jobs = nullptr;  // story jobs (Chapter 1 checks)
    std::vector<int> official_cars;          // ids of the official cars (One of Each)
    size_t photos = 0;                       // photos in the mechanic's folder
    bool made_custom = false;                // a car of the player's own in userdata/custom (Designer)
    bool made_model = false;                 // a car made in the Model Creator (Model Maker)
};

bool badge_earned(const Mechanic& m, const std::string& id);
std::string badge_date(const Mechanic& m, const std::string& id);  // "" when not earned
int badges_earned(const Mechanic& m);
// Secrets (Fett: every secret unlock says how many are found and how many are left): the secret badges.
struct SecretCount { int found = 0, total = 0; };
SecretCount secret_count(const Mechanic& m);
std::string secret_line(const Mechanic& m);  // "Secret 3 of 15 found, 12 left."

// Titles: how each was earned (Garage Records Titles tab). earn_title adds it once (titles are never taken away)
// with the day and how; title_info reads it back with the Rare / Secret tags and a congratulations note.
struct TitleInfo {
    std::string name, how, date, note;
    bool rare = false, secret = false;
};
bool earn_title(Mechanic& m, const std::string& name, const std::string& how, const std::string& date);
TitleInfo title_info(const Mechanic& m, const std::string& name);
std::string story_title_how(int job_id);  // "Finished a Chapter 2 story job"

// Checks every badge not yet earned; earned ones get today's date. Returns the indexes newly earned, in order.
std::vector<int> award_badges(Mechanic& m, const BadgeFacts& f, const std::string& date);

// Bookkeeping for the car badges, from the car on the workshop floor: a bare frame (Ground Up starts), every part
// fitted at full condition (Like New; a car bought rusty = Junk restored).
void note_workshop_car(Mechanic& m, const OwnedCar& c, const Auto& car);
// Bookkeeping when a job is paid: extras all done (and the streak), half the deadline time, rat rod paint, the car.
void note_job_paid(Mechanic& m, const Job& j, const Auto* car, int seconds_on_job, const std::string& car_folder);
// The extras part of it (all done, streak, half time, rat rod).
void note_job_extras(Mechanic& m, const Job& j, const Auto* car, int seconds_on_job);
// A car bought at auction: price, and whether its paint was rusty (Barn Find, Junk). Sold: Flip, Barn Find.
void note_car_bought(Mechanic& m, const OwnedCar& c, float price);
void note_car_sold(Mechanic& m, const OwnedCar& c, float price);

}  // namespace gh
