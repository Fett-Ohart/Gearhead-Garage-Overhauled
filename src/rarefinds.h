// Enhanced shop growth, Phase 7 story side (U19-U25): how each of the 30 rare vehicles (V1-V30, built by the rare
// vehicles thread, car.json unlock "secret") comes to you. Nearly all are earned: a character brings theirs in as a
// job (U20), some come back for a second visit (U21), some offer to sell or leave you the car (U22), a few come
// through a chain of tips on the office computer and in the shop news that ends at a barn (U23), two are pure
// surprises (V16 auction lot, V22 junkyard barn find), and a hidden counter makes each one turn up for sure once its
// moment has come (U24). A find whose vehicle isn't in the pack yet just waits. State: Mechanic::crew["finds"].
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace gh {
struct Mechanic;
}

namespace gh::rarefinds {

using Rng = std::function<float()>;  // 0..1
using Have = std::function<bool(const std::string& folder)>;  // the vehicle is in the pack

enum class Route {
    visit,  // a character brings it in as a job; when done: gift, offer, or nothing yet (the next visit has it)
    offer,  // someone offers to sell it (or gives it: price 0), no job first
    rumor,  // tips over a few weeks, then it's found in a barn (yours for the price)
};

struct Find {
    const char* id;      // unique key ("model_t", "collector_1")
    const char* folder;  // the vehicle; for a visit the vehicle they bring in (may be an ordinary one: "tbird")
    Route route;
    const char* when;    // condition (see open()): "badge:barn_red", "find:model_t", "rank:6", "rival:peace" ...
    const char* who;     // who it is (the caption), "" none
    const char* person;  // painted roster id for the face, "" none
    const char* title;   // the pop-up title
    const char* text;    // the visit's request, the offer, or the barn find
    const char* after;   // a visit: what they say when it's done ("" nothing)
    const char* gives;   // a visit: the folder they leave or sell you after it ("" none)
    float price;         // what it costs you (0: a gift)
    std::vector<const char*> tips;  // rumor: the tips, one a week, before the find
};
const std::vector<Find>& finds();
const Find* find(const std::string& id);

// Its moment has come (the condition holds and it isn't done yet).
bool open(const Mechanic& m, const Find& f, int day);
bool done(const Mechanic& m, const std::string& id);
void mark_done(Mechanic& m, const std::string& id, int day);

// U24: once open, the chance a waiting find turns up grows with every random job, so it always does in the end.
float chance(const Mechanic& m, const Find& f);
// A random customer's turn: a visit that is due (in place of the customer), or nullptr.
const Find* visit_due(Mechanic& m, int day, const Have& have, const Rng& rnd);
// The visit's job is done: what follows (the gift or offer folder, "" none). Marked done unless it leaves a car
// (then delivered() once it's in the lot, or declined()).
struct After { std::string text, folder; float price = 0; };
After visit_done(Mechanic& m, const std::string& id, int day);
// The visit in progress (its job taken), "" none.
std::string active(const Mechanic& m);
void set_active(Mechanic& m, const std::string& id);

// Once a game week: rumor tips (news lines), and at most one offer or barn find to put to the player.
struct Week {
    std::vector<std::string> news;
    const Find* offer = nullptr;  // an offer or a rumor's end: title/text/price from the Find
    bool owed = false;            // a visit's car that waited for room in the lot: its after text and gives
};
Week weekly(Mechanic& m, int day, const Have& have, const Rng& rnd);
// What the find leaves you with (a visit's gives, else its own vehicle).
std::string prize(const Find& f);
// The lot had no room: the car waits, and comes up again with the next week.
void owe(Mechanic& m, const std::string& id);
// It's in your lot (or paid for): done, and no longer owed.
void delivered(Mechanic& m, const std::string& id, int day);
// The player said no to an offer: it's gone for good (a rare car passed up), except barn finds, which wait a while.
void declined(Mechanic& m, const std::string& id, int day);

// The Collection rows: name of the vehicle, found or not ("???" until found).
struct Row { std::string name; bool found = false; };
std::vector<Row> collection(const Mechanic& m);

}  // namespace gh::rarefinds
