// Enhanced career pacing (not in the original): slower skill levels, story jobs spaced out by random jobs,
// and fees tuned so the story takes four to five times as long. Original mode never calls any of this.
#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "assets.h"
#include "cardef.h"
#include "jobs.h"
#include "mechanic.h"

namespace gh {

inline constexpr int kChapter2First = 100;  // story job numbers from here on belong to Chapter 2

// A Chapter 2 act: its job numbers and the skill level it waits for.
struct Act { int first, last, min_skill; };
inline constexpr std::array<Act, 5> kActs{{
    {100, 109, 2},  // Act 1: Ranger Rita and Mrs. Pickett
    {110, 116, 2},  // Act 2: Slick Vinnie and returning customers
    {117, 120, 3},  // Act 3: Old Hank
    {121, 124, 3},  // Act 4: the restoration
    {125, 129, 4},  // Act 5: race season
}};
inline constexpr int kDecemberFirst = 130, kDecemberLast = 132;

// Every story job in the list with a number below the act (or chapter) done. Jobs not in the list count as done.
bool chapter1_done(const Mechanic& m, const std::vector<Job>& jobs);
bool act_done(const Mechanic& m, const std::vector<Job>& jobs, int act);

// Which levels the Enhanced rules have reached (index 1..4; 0 unused). Each level needs all of its goals:
// Novice 9 story jobs; Handy 20 story jobs, $15,000 and 5 random jobs; Expert Chapter 1 and Acts 1-2,
// $35,000 and 15 random jobs; Mekada Acts 3-4, $100,000 and 30 random jobs. Owned cars don't count.
std::array<bool, 5> enhanced_levels(const Mechanic& m, const std::vector<Job>& jobs);
std::optional<std::string> check_skill_enhanced(Mechanic& m, const std::vector<Job>& jobs);

// A story job's fee: Enhanced trims the one job that paid a third of the whole story.
float story_fee(const Job& j, bool enhanced);

// Random jobs needed before the next story customer turns up (Enhanced): none for the first three story
// jobs, then 1-2 in Chapter 1 and 2-4 in Chapter 2. The roll is kept on the mechanic so it stays put.
int story_gap(const Mechanic& m, const Job& next);
bool story_ready(const Mechanic& m, const Job& next);

// Chapter 2 jobs from story/chapter2.json: a readable list (car by folder, parts by name, faces from the random
// customers' pictures) turned into ordinary jobs. Fails with a message on any unknown car, part or field.
bool parse_story(const nlohmann::json& doc, const AssetPack& pack, const std::vector<CarInfo>& cars, std::vector<Job>& out,
                 std::string& error);
bool load_story(const AssetPack& pack, const std::vector<CarInfo>& cars, std::vector<Job>& out, std::string& error);

// The next story job. Original: the lowest undone job below 100, like the original. Enhanced: the December jobs
// first in December (once Chapter 1 is done), then Chapter 1, then Chapter 2 act by act; when the next act
// waits for a skill level, nothing, and gate_act says which act (else -1). Gaps (story_ready) are the caller's.
const Job* story_next(const std::vector<Job>& jobs, const Mechanic& m, const std::vector<CarInfo>& cars, bool enhanced,
                      bool december, int* gate_act = nullptr);
bool is_december_job(int id);
// What a random customer says when an act's gate is closed ("Heard Old Hank is looking for a mechanic...").
const char* gate_rumour(int act);
// The note before the first Chapter 2 job.
extern const char* const kChapter2Title;
extern const char* const kChapter2Note;

// Bookkeeping when a job is paid (both modes; only Enhanced reads it). roll: [0, 1).
void count_job(Mechanic& m, bool random_job, float roll);

}  // namespace gh
