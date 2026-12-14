// Jobs (Job/globjob.cpp in the original): customers bring a car in with something to fix and pay a fee
// when it's done. Loaded from the .jpk job packs (converted to jobs/<pack>/<pack>.jpk.json).
#pragma once

#include <array>
#include <string>
#include <vector>

#include "assets.h"
#include "autocar.h"
#include "cardef.h"

namespace gh {

struct Mechanic;

// A requirement (JS_): type 0 = one part (subject = PD_ID), type 1 = a region (subject 0 whole car,
// 1 engine, 2 body, 3 running gear). condition: the grade wanted; -1 at the start = the part is missing.
struct JobReq { int type = 0, subject = 0, condition = 3; };

struct JobPhase {
    int type = 0;        // 0 = the request, 1 = a hint, 2 = the thank-you
    std::string text;
    int image = 0;       // index into the pack's pictures
};

struct Job {
    int id = -1;                     // JOB_ID: also the mechanic's completed-jobs bit
    int car_id = -1;                 // JOB_CARID
    int anxiety = 0;                 // JOB_ANXIETY: shown as the difficulty
    float fee = 0;                   // JOB_FEE
    std::array<float, 3> color{};    // JOB_CARCOLOR (all 0 = the car's own random color)
    std::array<bool, 4> legal{{true, true, true, true}};  // JOB_LEGALMODES: tabs usable (complete, engine, body, rgear)
    bool allow_custom = false;       // JOB_ALLOWCUSTOMPARTS
    std::vector<JobPhase> phases;
    std::vector<JobReq> start, complete;
    std::vector<std::string> images;  // pack-relative paths of the phase pictures
    // Chapter 2 rules (not in the original's job format; story/chapter2.json, career.h). paint: the paint chart
    // color the car must be handed back in (-1 none); budget: the most of the player's money the job may use
    // (0 none); reward: a title, a cash bonus, and whether this payoff may include a reward car.
    int paint = -1;
    float budget = 0;
    std::string reward_title;
    float reward_bonus = 0;
    bool reward_car = false;
    std::string reward_paint;  // an extra paint color unlocked (ExtraPaint key)
    std::string reward_unlock; // another unlock key ("decal:bar_h_brand"); a decal also comes with one free pack
    std::string reward_note;   // what the customer says about it
    std::string reward_vehicle; // Chapter 3: a car or bike (folder) left in the lot, always (when there's room)
    int arrive_worn = 0;       // Enhanced: how aged the paint is when the car comes in (OwnedCar.worn)
    bool special = false;      // a rare special customer (Enhanced): never a story step, comes in place of a random job
    std::string holiday;       // a holiday arc job (story/holidays.json): only offered on that holiday (talk When::holiday id)
    int eggs = 0;          // Enhanced Easter egg hunt (src/egghunt.h): painted eggs hidden on the car, a tip of egg_pay each
    float egg_pay = 0;
    int after = -1;            // Chapter 2: offered right after this story job, as part of its act (career.h story_slot)
    // Special customers only (Enhanced, story files): needs: comes only once that job is done (a regular's next
    // visit, Farmer Earl); months: only in these months 1-12 by the PC's clock (empty: any); min_skill: from this level.
    int needs = -1;
    std::vector<int> months;
    int min_skill = 0;
    // Job extras (Enhanced, career.h): asked for besides the repair. kind: decal (a = decal id, b = part id or -1
    // for anywhere), paint (a = chart color, whole car), upgrade (a = part to fit), remove (a = part to take
    // off), deadline (minutes of work; pay = the tip for making it), wheels (parts: a rim and a tire for every wheel, all
    // to be fitted), perf (a = 0 horsepower or 1 handling, b = the score wanted at least; parts: an upgrade that gets
    // there, for the hint). pay is what the extra adds to the fee.
    struct Extra {
        enum Kind { decal, paint, upgrade, remove, deadline, rusty, wheels, perf, inside } kind = decal;  // inside: interior color (a)
        int a = -1, b = -1, minutes = 0;  // paint (Enhanced paint round 2, E1): a the color, b the finish wanted (-1 any)
        float pay = 0;
        int style = -1;                    // paint: the paint style wanted (PaintTex::Style), -1 none
        std::vector<int> parts;
    };
    std::vector<Extra> extras;
    std::string person_mood;  // and the mood they ask in (empty: worried)
    std::string person;    // Enhanced: a story job's own painted person (people.json id), in place of its old face
    nlohmann::json talk;   // Enhanced customer talk (talk.h): who, mood, events; null for story jobs and Original
    nlohmann::json diag;   // Enhanced diagnose job (diagnose.h): the hidden fault(s) and the hunt so far; null otherwise
    std::vector<int> has;  // parts already on the car when it comes in, in place of the stock part they swap with

    std::string request() const;     // the first type-0 text
    std::vector<const JobPhase*> hints() const;
    const JobPhase* thanks() const;
    std::string difficulty() const;  // Easy, Medium, Hard, Expert
    bool has_color() const { return color[0] > 0 || color[1] > 0 || color[2] > 0; }
};

// Every job in every pack, by id.
std::vector<Job> load_jobs(const AssetPack& pack);

// The car as the customer brings it in: stock, then the start requirements applied.
void setup_job_car(const Job& job, Auto& car);
// Every stock part (or an alternative to it) fitted, in the region (0 = whole car).
bool car_complete(const Auto& car, int region);
// Start Engine (0x443f2b): no starter motor (PD_SPECIAL 2) fitted = only a click; the engine incomplete or
// worn (its parts' average grade below 2) = cranks but won't catch; otherwise it starts.
enum class EngineStart { no_starter, false_start, runs };
EngineStart engine_start(const Auto& car);
// The requirement met on the car right now.
bool req_met(const JobReq& r, const Auto& car);
bool job_done(const Job& job, const Auto& car);
// Enhanced Catalog "Order Missing": the stock parts a job still needs that are neither on the car in good enough
// shape nor waiting in the Parts Bin (bin). Parts that sit on other missing parts are included; alternatives to
// a fitted part (a mutex clash) are not. Each id once, in the car's own order.
std::vector<int> parts_to_order(const Job& job, const Auto& car, const std::vector<FittedPart>& bin);
// The next job for the mechanic: the lowest id not done yet whose car is in the game. nullptr: none left.
const Job* next_job(const std::vector<Job>& jobs, const Mechanic& m, const std::vector<CarInfo>& cars);
const Job* find_job(const std::vector<Job>& jobs, int id);

}  // namespace gh
