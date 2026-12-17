// Enhanced shop growth, Phase 6 (N1-N10): rare hires you find. Five written people (the painted roster's "rare"
// crew) who only turn up through a moment of their own at a random time in the career: one for sure, now and then a
// second, very rarely a third, the one you meet shuffled across the careers on this computer. You take them in or
// send them away; sent away, their story goes on without you (N9). They grow loyal fast (N8), and two secret badges
// count them (N10). The old-timer first wants his truck fixed (a special customer job, story/farm.json 325).
// The state lives in Mechanic::crew["rare"]; the hires themselves are ordinary Staff with a "rare:<kind>" trait.
#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "staff.h"

namespace gh {
struct Mechanic;
}

namespace gh::rarehires {

using Rng = std::function<float()>;  // 0..1

struct Kind {
    const char* id;      // teen, oldtimer, second, prodigy, comeback
    const char* person;  // painted roster id (people.json)
    const char* name;
    const char* title;   // the pop-up's title
    const char* intro;   // how you meet them (ends with the question)
    const char* take;    // %d: the bay they start in
    const char* send;
    const char* later;   // N9: a while after you sent them away
};
const std::vector<Kind>& kinds();
const Kind* kind(const std::string& id);
// The rare kind of a hire ("" for ordinary crew).
std::string kind_of(const Staff& s);

// The old-timer's truck job (story/farm.json).
inline constexpr int kTruckJob = 325;

// Sets up the career's rare meetings once (count and days), preferring the people met least in other careers on this
// computer (met_elsewhere: kind -> careers that met them).
void plan(Mechanic& m, int day, const std::map<std::string, int>& met_elsewhere, const Rng& rnd);
bool planned(const Mechanic& m);
int planned_count(const Mechanic& m);
// Called once a game day: when a meeting is due and the shop has a bay for one more, it becomes the question
// waiting (asking()) or, for the old-timer, his truck job opens. Returns the kind that came up ("" none).
std::string day_check(Mechanic& m, int day);
// The question waiting for an answer ("" none).
std::string asking(const Mechanic& m);
// The old-timer's truck job may come in (a special customer, before any other).
bool truck_open(const Mechanic& m);
// His truck is done: he asks to join.
void truck_done(Mechanic& m);
// The answer. Taken: a Staff in the first free bay (false when no bay is free: the question waits). Sent: N9.
bool take(Mechanic& m, const std::string& kind, int day);
void send(Mechanic& m, const std::string& kind, int day);
// C1 (economy audit): said yes with every bay taken: they wait and start in the first bay that frees (weekly()).
void wait(Mechanic& m);
bool waiting(const Mechanic& m);
// Kinds met this career (taken or sent).
std::vector<std::string> met(const Mechanic& m);
std::vector<std::string> taken(const Mechanic& m);
// Once a game week: lines for the shop news (N9 later news, the teen's first car, the end of the grumbling) and the
// N10 badge stats (rare_teen_expert, rare_family).
std::vector<std::string> weekly(Mechanic& m, int day);
// Crew rules for rare hires (crew.cpp): the speed, slip-up and learning factors and the loyalty they gain a week.
float speed_factor(const Staff& s);
float botch_factor(const Staff& s);
float learn_factor(const Mechanic& m, const Staff& s);  // < 1: steps come sooner
float loyalty_boost(const Staff& s);
// The second chance's first four weeks: a few customers grumble (fee factor).
float fee_factor(const Mechanic& m, const Staff& s, int day);
// The prodigy may be lured away (weekly chance), the old-timer retires after about four months.
float poach_chance(const Staff& s);
bool retires(const Staff& s, int day);
// N8: loyalty as 0-5 stars for the crew card ("loyalty 3 of 5").
int stars(const Staff& s);
std::string stars_text(const Staff& s);

}  // namespace gh::rarehires
