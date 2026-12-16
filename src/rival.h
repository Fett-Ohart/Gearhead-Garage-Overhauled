// Enhanced shop growth, Phase 6 (C5): one rival, with a story, in about one career in three. At a random time either
// a hire who left on bad terms or Vince Darrow (a written helper who pitches in at your counter for a few weeks, even
// in a one-bay shop) opens a shop down the road. While it's open the rival bids against you at the Auction and now and
// then a customer goes to them instead of to a hire's bay; the weekly news says how it's going. After a while, with
// enough of your own work done, the story ends with you making peace (the Good Neighbor title). Leaving hires on bad
// terms makes a rival more likely. The state lives in Mechanic::crew["rival"].
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace gh {
struct Mechanic;
}

namespace gh::rival {

using Rng = std::function<float()>;  // 0..1

enum class Phase { none, waiting, helping, open, peace };
Phase phase(const Mechanic& m);
std::string name(const Mechanic& m);    // who it is ("Vince Darrow" or the ex-hire)
std::string person(const Mechanic& m);  // their painted roster id
std::string shop(const Mechanic& m);    // the rival shop's name ("Darrow Motors")
bool ex_hire(const Mechanic& m);

// Decides once per career whether a rival comes and when (about 1 in 3; sore leavers raise the odds later on).
void plan(Mechanic& m, int day, const Rng& rnd);
bool planned(const Mechanic& m);
// Hires who left sore make a rival more likely: called when one is let go or leaves unhappy.
void sore_leaver(Mechanic& m, const std::string& name, const std::string& person, int day, float roll);

// One game week. Returns the news lines; `title`/`text` set when a moment needs a pop-up (the start, the peace).
struct Week {
    std::vector<std::string> news;
    std::string title, text;
    float cash = 0;  // the helper's weekly tip money
    bool peace = false;
};
Week weekly(Mechanic& m, int day, int jobs_done, const Rng& rnd, const std::string& date);

// While the rival shop is open: a lot on the block draws their bid (the price climbs higher), and a customer may go
// to them instead of to a hire's bay.
bool bids_today(const Mechanic& m, float roll);
bool takes_customer(const Mechanic& m, float roll);
void customer_lost(Mechanic& m);

}  // namespace gh::rival
