// Random customer jobs (Job/jobgen.cpp in the original, 0x44f98d): once the scripted jobs are done, a
// customer brings in a random car with a few damaged or missing parts, and says what's wrong in words
// built from Jobs/random/comments.txt (customers' faces, greetings, and sentence templates with
// %Variables).
#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "assets.h"
#include "cardef.h"
#include "jobs.h"

namespace gh {

struct CommentBook {
    struct Var { std::string kind; std::vector<std::string> options; };  // Random, CondRange, PercRange, RegionName
    struct Customer { std::string happy, sad, pre, post, thank; bool added = false; };  // added: ours, Enhanced only
    std::map<std::string, Var> vars;
    std::map<std::string, std::vector<std::string>> symptom, cause;  // by "Complete", "Engine", "Body", "RGear"
    std::vector<std::string> region_perc, part_dam, part_gone;
    std::vector<Customer> customers;
    std::map<std::string, std::vector<std::string>> bike_symptom, bike_cause;  // comments_bike.txt (Enhanced)
    // semis ("rig") and campers/RVs ("camper"): comments_rig.txt, comments_camper.txt (Enhanced), by talk group
    std::map<std::string, std::map<std::string, std::vector<std::string>>> kind_symptom, kind_cause;
};

bool parse_comments(const std::string& text, CommentBook& book);
// comments.txt, plus (marked added) the customers in our comments_extra.txt whose face pictures are in the pack.
bool load_comments(const AssetPack& pack, CommentBook& book);

using JobRandom = std::function<float()>;  // [0, 1)

// Motorcycle jobs: the customers' words with bike words ("car" -> "bike" or "motorcycle", "drove" -> "rode",
// "fender bender" -> "spill"), whole words only, keeping a leading capital.
std::string bike_words(const std::string& text, const JobRandom& rnd);
// Semi, camper and RV jobs: "car" in the customers' words becomes the vehicle's own word ("truck"/"rig",
// "camper"/"trailer", "RV"/"motorhome"), whole words only, keeping a leading capital. kind_id: car.json "kind".
std::string kind_words(const std::string& text, const std::string& kind_id, const JobRandom& rnd);
// Bike customers (faces that fit a motorcycle): most bike jobs come from them, the rest from anyone.
bool bike_face(const std::string& happy_picture);

// What a sentence talks about: the part, its region, how bad (condition 0..3) and how much (0..1).
struct CommentContext { std::string part; int region = 0; float cond = 1.5f; float perc = 0.5f; };
// Fills in %Variables (and %PartName); sentences start with a capital letter.
std::string expand_comment(const CommentBook& book, const std::string& text, const CommentContext& ctx, const JobRandom& rnd);

constexpr int kRandomJobId = 5000;
constexpr int kSantaCarId = 1225;   // Santa's Sleigh (the Santa update's car)

// Enhanced changes to random jobs (src/changes.cpp); all off = exactly the original's jobs.
struct JobTuning {
    int skill = 0;       // the mechanic's skill level, 0..4
    bool pay = false;    // pay grows with skill, at least kMinFee
    bool size = false;   // bigger jobs more often at higher skill
    bool text = false;   // tidier wording, missing parts named in one sentence
    bool new_customers = false;  // the rebuild's added customers (comments_extra.txt) may turn up
    bool owner = false;  // Owner mode: Enhanced pay x econ::Tuning::owner_pay
};
constexpr float kMinFee = 25;
// Bike job fees (Enhanced pay) times this, by skill: a bike has cheaper parts but about twice the bolts per part, and
// the top skill's cars (Indycar, big jobs) pay much more. Pace sim: bikes near cars in pay per bolt at every level.
float bike_labour(int skill);  // the bike type's labor dial (1 since economy I2)
float pay_factor(int skill);    // 1, 1.2, 1.4, 1.6, 1.8 (no longer used for job fees: economy.h labor)
float big_job_chance(int skill);  // 0, 0.1, 0.2, 0.3, 0.4
// The tidy-up of a customer's words: odd wording from comments.txt, doubled spaces, a capital after "says".
std::string tidy_request(std::string s);  // never a scripted job number; not ticked off in the completed-jobs bits

// A random job on this car model, or nothing if the book is empty or no damage came up.
std::optional<Job> make_random_job(const CommentBook& book, const CarDef& def, const JobRandom& rnd, const JobTuning& t = {});

// Jobs are kept in the save while they run (random ones can't be looked up again).
nlohmann::json job_to_json(const Job& j);
std::optional<Job> job_from_json(const nlohmann::json& j);

}  // namespace gh
