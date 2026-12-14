// Enhanced shop growth: the people who work for the shop. One record for every kind of hire, so crew in the bays
// (H1-H13), managers of the extra locations (L1-L8) and hauling drivers (semis thread) share the same code: hidden
// skill, honesty and loyalty that the player only learns from hints, pay as a base plus a share, a weekly report,
// check-in decisions kept as data, and firing. What each role does each day lives in its own module.
#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace gh {

struct Mechanic;

enum class StaffRole { crew, manager, driver };
enum class StaffNature { ambitious, steady, lifer };  // C9: who moves on, who stays for good

// A choice put to the player now and then (L3, haul check-ins): a question and two or three answers.
struct StaffChoice {
    std::string label, hint;
    nlohmann::json effects;  // what the answer does, read by the role's module ({"cash": -400, "loyalty": 0.1, ...})
};
struct StaffDecision {
    std::string id, question;
    std::vector<StaffChoice> choices;
    int due_day = 0;  // skipped past this game day: the hire decides (the first choice)
};

struct Staff {
    std::string id;           // unique in the save ("crew_7", "mgr_2", "drv_1")
    std::string name;
    std::string person;       // people.json / painted roster id for the face and 3D look, "" none yet
    StaffRole role = StaffRole::crew;
    StaffNature nature = StaffNature::steady;
    std::vector<std::string> traits;  // "careful", "fast", "bodywork" ...
    int rank = 0;             // 0 Learning .. 4 Mekada, like the player's skill
    int steps = 0;            // steps inside the rank (R1)
    float skill = 0.5f;       // hidden 0..1: how good they really are at the job
    float honesty = 0.8f;     // hidden 0..1
    float loyalty = 0.3f;     // 0..1, grows with fair pay and time
    float base_pay = 0;       // per week (managers) or per job/load (crew, drivers)
    float share = 0;          // 0..1 of the fee, profit or load
    int hired_day = 0;        // game day (calendar.h)
    int jobs = 0;             // jobs or loads done
    int location = -1;        // -1 the home shop, else an extra location (managers)
    int bay = -1;             // crew: the bay they work, -1 none
    bool raise_asked = false; // C10: once per rank
    std::vector<StaffDecision> waiting;  // decisions not answered yet

    nlohmann::json to_json() const;
    static Staff from_json(const nlohmann::json& j);
};

namespace staff {

// What the player can tell after `days` on the job: vague early, clearer with time ("Seems careful", "Hard to read").
std::string skill_hint(const Staff& s, int days);
std::string honesty_hint(const Staff& s, int days);
// Loyalty after a week: up with fair pay and time, down when underpaid. `fair` is what the market pays for the rank.
void week_loyalty(Staff& s, float paid, float fair);
// The rank's fair pay per job for crew (base), used by ads and raises.
float fair_pay(int rank);
// Takes a decision answer (or the default when skipped); returns the choice's effects for the role's module.
nlohmann::json answer(Staff& s, const std::string& decision_id, int choice);
// Decisions past their day get the hire's own answer (the first choice). Returns their effects, one per decision.
std::vector<nlohmann::json> expire(Staff& s, int day);
// The next free id for a role ("crew_3").
std::string next_id(const std::vector<Staff>& all, StaffRole role);
const char* role_key(StaffRole r);

}  // namespace staff
}  // namespace gh
