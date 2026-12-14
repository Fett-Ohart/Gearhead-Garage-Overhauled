// Enhanced mechanic ranks (shop growth R1, R2, R5, R6): steps inside each rank, ranks past Mekada, small perks
// and the shop's own rank. Mechanic::skill (0..4) stays as it is: it still sets how rough cars come in, the job
// pools and the talk. Everything here sits on top of it and is worked out from the save, so the only hook is
// check() after a job.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "mechanic.h"

namespace gh {
struct Job;
}

namespace gh::ranks {

constexpr int kSteps = 3;   // I, II, III inside every rank
constexpr int kTiers = 7;   // Learning, Novice, Handy, Expert, Mekada, Master Mekada, Grand Mekada
// Rank points: a story or special job counts 2, any other job 1.
int points(const Mechanic& m);
// Points from one step to the next inside a tier.
int per_step(int tier);
// The rank tier: 0..4 = Mechanic::skill (Learning .. Mekada), 5 Master Mekada, 6 Grand Mekada.
int tier(const Mechanic& m);
// 0, 1 or 2: the step inside the tier.
int step(const Mechanic& m);
// Steps climbed in the whole career (tier * 3 + step), for perks and badges.
int total_steps(const Mechanic& m);
// "Handy II", "Master Mekada III".
std::string name(const Mechanic& m);
std::string tier_name(int tier);
// After a job (Enhanced): Master Mekada once Chapters 3 and 4 are done at Mekada III, Grand Mekada once Chapter 5
// is done at Master III. Starts the step count over when the rank went up and returns a line for a new step or
// rank ("You're Handy II now."). Never takes a rank or step away.
std::optional<std::string> check(Mechanic& m, const std::vector<Job>& jobs);
// The same with the story already looked up (tests).
std::optional<std::string> check_with(Mechanic& m, bool chapters_3_4_done, bool chapter_5_done);
// R3: the rank test. A test car from the trade school, a set repair against the clock, before Handy, Expert and
// Mekada (career.h rank_test_due says when). Pass and the rank comes; fail and another comes after a few jobs.
bool test_passed(const Mechanic& m, int level);
bool test_ready(const Mechanic& m);  // not waiting after a failed test
bool is_test(const Job& j);
int test_level(const Job& j);  // the level a test job is for, -1 not a test
// Turns a made-up random job into the test for `level`: the school's words, a deadline, a small fee.
void make_test(Job& j, int level);
// The test car came back: passed if it was done inside its time. Returns the line to show.
std::string test_result(Mechanic& m, const Job& j, int seconds_on_job, bool timers_on);
// R5 small perks: the Catalog discount for this rank and step (0 .. 0.08).
float catalog_discount(const Mechanic& m);
// R8: small specialist ladders earned by working those vehicles: bikes, off-road, big rigs, tractors and paint.
// Each gives "<Field> Hand" at 5 jobs, "<Field> Pro" at 20 and "<Field> Master" at 50 ("Bike Pro"). Only earned ones.
std::vector<std::string> specialties(const Mechanic& m);
// R6: the shop's own rank, from its full bays: Corner Shop, Garage, Auto Center, Big Garage.
std::string shop_rank(const Mechanic& m);

}  // namespace gh::ranks
