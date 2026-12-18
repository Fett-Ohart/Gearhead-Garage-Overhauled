// Enhanced StoreRoom: a room beside the Workshop where spare parts of any car model are kept and taken back later
// (Mechanic::store, save key "store"). Bought early and small (an 8-spot corner rack), then grown in shelving
// steps. Space is counted in quarter spots: a part takes one spot (4), a tire or rim a quarter (four make a set),
// a big part (block, body panel, frame) two or three spots and needs low shelves. Original mode never shows it.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "cardef.h"
#include "jobs.h"
#include "mechanic.h"

namespace gh::storeroom {

// The shelving steps: spots and price. Step 1 is buying the room (A5); 2..5 are the upgrades (C3).
struct Step {
    int spots;
    int cost;
    const char* name;
};
constexpr Step kSteps[] = {{8, 400, "Corner rack"}, {24, 1000, "Lean-to"}, {48, 2000, "Longer shed"},
                           {96, 4000, "Tires and loft"}, {160, 7500, "Full shed"}};
constexpr int kLevels = 5;
constexpr int kUnlockJobs = 3;  // jobs paid before the room is for sale

using DefFor = std::function<const CarDef*(int car_id)>;

// Jobs paid so far (story and random): the clock that "22 jobs ago" and notes fading use.
int jobs_paid(const Mechanic& m);
// The room is open in this save (bought, or a Sandbox garage, which has the full shed).
bool open(const Mechanic& m);
int level(const Mechanic& m);  // 0 not bought, 1..5 (Sandbox 5)
int spots(const Mechanic& m);  // whole spots on the shelves now
// For sale yet? (bought rooms: the next step; not bought: after kUnlockJobs jobs). The step, or nullptr at the top.
const Step* next_step(const Mechanic& m);
bool for_sale(const Mechanic& m);
// Pays for the next step. "" done, else why not ("You don't have the cash!").
std::string buy_next(Mechanic& m);

// Quarter spots a part takes: 1 tire/rim, 4 most parts, 8 or 12 big parts (PartDef::store_size overrides).
int size_q(const PartDef& d);
inline bool big(const PartDef& d) { return size_q(d) > 4; }
// Quarter spots in use, all and on the low shelves (big parts).
int used_q(const DefFor& def, const Mechanic& m);
int used_low_q(const DefFor& def, const Mechanic& m);
int low_q(const Mechanic& m);   // quarter spots of low shelves (the rack setup slider, store_low quarters)
// Room for one more of this part? "" yes, else why not ("The shelves are full." / "No low shelf free ...").
std::string room_for(const DefFor& def, const Mechanic& m, const PartDef& d);
// Spots used and total for the shelf-space board ("18 of 24 spots"), rounded up.
int used_spots(const DefFor& def, const Mechanic& m);

// Puts a part on the shelves. "" done, else why not. The part arrives unbolted, as in a bin.
std::string put(const DefFor& def, Mechanic& m, OwnedPart p, const std::string& from);
// Takes shelf item i off (back to its model's Parts Bin when take_to_bin; returns it either way).
OwnedPart take(Mechanic& m, size_t i, bool to_bin = true);
// Repairs item i on the shelf: what it costs (0 when it can't be repaired: perfect or scrap only).
float repair_price(const DefFor& def, const Mechanic& m, size_t i);
// "" done (paid and fixed), else why not.
std::string repair(const DefFor& def, Mechanic& m, size_t i);
// Scraps item i for the same money as the Parts Bin's Scrap square. Returns what it paid.
float scrap(const DefFor& def, Mechanic& m, size_t i);
// Moves item i onto the sell pile. false when the pile is full.
bool to_sell_pile(Mechanic& m, size_t i);
// keep-safe: the player's pin or the shared keep? rule (sellpile::keep_flag). Kept parts are skipped by clean-ups.
bool kept(const DefFor& def, const Mechanic& m, size_t i);
// Bulk clean-up (F4): scraps every unpinned, not-keep? part in condition <= max_condition that fits none of the
// player's own vehicles. Returns how many went and adds the money to cash (*paid gets it too).
int clean_up(const DefFor& def, Mechanic& m, int max_condition, float* paid = nullptr);

// Fits one of the player's own vehicles (a car in the lot or on the floor, not a customer's)?
bool fits_mine(const Mechanic& m, const OwnedPart& p);
// Fits the vehicle on the workshop floor (its model)?
inline bool fits_car(const OwnedPart& p, int car_id) { return p.car_id == car_id; }

// Leftovers never vanish (B5): when the last vehicle of a model leaves, its Parts Bin moves onto the shelves as far
// as there is room (the rest stays in the model's bin, as before). Returns how many moved.
int move_leftovers(const DefFor& def, Mechanic& m, int car_id);

// Project shelves (G2): per car model the player owns or has parts for, how many of its parts are stored.
struct Project {
    int car_id;
    int stored;
};
std::vector<Project> projects(const Mechanic& m);

// Notes (K3b): adds what a customer said (a trade tip) if it isn't there yet. Notes fade after kNoteJobs jobs.
constexpr int kNoteJobs = 7;
void add_note(Mechanic& m, const std::string& who, const std::string& text, const std::string& part);
void fade_notes(Mechanic& m);  // after each paid job: old open notes fade (state 3)

// B10: Restart puts the Parts Bin back as it was at the start, so parts stored from it during the job leave the
// shelves again (no copies). Returns how many. job_ended clears the marks when a job is paid or dropped.
int restart_job(Mechanic& m, int job_id);
void job_ended(Mechanic& m);  // the open job in the current bay is paid or dropped: its marks go (other bays keep theirs)
void clear_job_tags(Mechanic& m);  // Closed Down: no job is open anywhere
// Marks a part as the open job's (job id and bay: random jobs share one id).
void tag_for_job(Mechanic& m, StoredPart& s);
void tag_for_job(Mechanic& m, SellItem& s);
// A shelf part taken into the open job's Parts Bin: remembered so RESTART can put it back on the shelf.
void taken_for_job(Mechanic& m, const StoredPart& s);

// G4: a car to go with your parts. The model whose stock parts are best covered on the shelves (at least 3 in 4
// distinct stock parts stored), until a car of that model has turned up at the auction once (stat
// "store_match:<id>"); -1 none. kMatchBoost is the extra share of picks it gets (1.25x its usual odds at most).
inline constexpr float kMatchBoost = 0.25f;
int match_model(const DefFor& def, const Mechanic& m);
void match_seen(Mechanic& m, int car_id);  // a car of that model was on the block: the boost ends for it

// E3: rarely, a bare metal part (frame, panel, bumper, hood ...) that has sat on the shelf for kRustJobs jobs or
// more picks up rust: down one condition step (never below worn), once per part, never a keep-safe one. Called
// after each paid job with a roll per part; returns the shelf indexes that rusted.
inline constexpr int kRustJobs = 40;
inline constexpr float kRustChance = 0.02f;
bool bare_metal(const PartDef& d);
std::vector<size_t> rust_shelf(const DefFor& def, Mechanic& m, const std::function<float()>& rnd);

// F5: a yard sale table on an auction Sale Day. Spares that fit none of your vehicles, not keep-safe, are for sale;
// buyers take a few (2..kSaleMax) at 70-90% of their worth. Returns how many went (and *paid the money).
inline constexpr int kSaleMax = 6;
int sale_candidates(const DefFor& def, const Mechanic& m);
int yard_sale(const DefFor& def, Mechanic& m, const std::function<float()>& rnd, float* paid = nullptr);

// K3b/K7-K9: tips and follow-ups. A customer at pickup mentions a spare part they have (add_tip writes the note
// in their words). On the Notes tab the player phones them (the wall phone) or, with the office PC, sends Shop
// Mail (ask). After the next paid job an answer comes in (answer_notes): an offer at a price, a higher price, the
// part dropped off for nothing, already sold, changed their mind, or no answer yet. accept buys an offer onto the
// shelves; decline turns it down. Replies are varied and never the same line twice in a row.
std::string add_tip(Mechanic& m, const std::string& who, int car_id, int part_id, const std::string& part,
                    const std::string& model, const std::function<float()>& rnd);
bool ask(Mechanic& m, size_t note);
std::vector<size_t> answer_notes(const DefFor& def, Mechanic& m, const std::function<float()>& rnd);
std::string accept(const DefFor& def, Mechanic& m, size_t note);
void decline(Mechanic& m, size_t note);

// B8: the Job Request's StoreRoom line: a part the job asks for that sits on the shelves ("A spare Holley 4-Barrel
// for this car is in your StoreRoom."), else how many spares of the job's model are stored; "" when none.
// def: the job car's definition (nullptr: count only).
std::string job_note(const Mechanic& m, const Job& j, const CarDef* def);
// Crew Stock (the office PC's Stock program + crew flips): shelf spares a hire may use on a flip of this model
// (not pinned Keep Safe or rare, not held for the job on the floor), the cheapest first.
std::vector<size_t> flip_spares(const DefFor& def, const Mechanic& m, int car_id);
// Takes those spares off the shelves (highest index first) until their worth reaches max_value; returns the worth used.
float use_for_flip(const DefFor& def, Mechanic& m, int car_id, float max_value, int* count = nullptr);

// "22 jobs ago" / "this job" for the part card.
std::string age_text(const Mechanic& m, const StoredPart& s);

}  // namespace gh::storeroom
