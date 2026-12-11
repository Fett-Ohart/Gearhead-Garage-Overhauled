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
    struct Customer { std::string happy, sad, pre, post, thank; };
    std::map<std::string, Var> vars;
    std::map<std::string, std::vector<std::string>> symptom, cause;  // by "Complete", "Engine", "Body", "RGear"
    std::vector<std::string> region_perc, part_dam, part_gone;
    std::vector<Customer> customers;
};

bool parse_comments(const std::string& text, CommentBook& book);
bool load_comments(const AssetPack& pack, CommentBook& book);

using JobRandom = std::function<float()>;  // [0, 1)

// What a sentence talks about: the part, its region, how bad (condition 0..3) and how much (0..1).
struct CommentContext { std::string part; int region = 0; float cond = 1.5f; float perc = 0.5f; };
// Fills in %Variables (and %PartName); sentences start with a capital letter.
std::string expand_comment(const CommentBook& book, const std::string& text, const CommentContext& ctx, const JobRandom& rnd);

constexpr int kRandomJobId = 5000;  // never a scripted job number; not ticked off in the completed-jobs bits

// A random job on this car model, or nothing if the book is empty or no damage came up.
std::optional<Job> make_random_job(const CommentBook& book, const CarDef& def, const JobRandom& rnd);

// Jobs are kept in the save while they run (random ones can't be looked up again).
nlohmann::json job_to_json(const Job& j);
std::optional<Job> job_from_json(const nlohmann::json& j);

}  // namespace gh
