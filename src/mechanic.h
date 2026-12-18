// The player's mechanic (mechanic.cpp in the original): name, skill level, cash, the cars they own and
// the parts they keep, plus the sign-in roster of up to 10 mechanics. Saved as JSON in the user folder
// (mechanics/<slot>.json); the original's .mek saves (MECH_ tags) can be read in too.
#pragma once

#include <array>
#include <map>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "dyno.h"
#include "decals.h"
#include "carlook.h"
#include "staff.h"

namespace gh {

// A part the mechanic owns (PART_): on a car, in the parts bin or out in the junkyard.
struct OwnedPart {
    int id = -1;          // PART_ID: the part's PD_ID in its car
    int car_id = -1;      // PART_AUTOID: CD_ID of the car model it belongs to
    int condition = 3;    // PART_CONDITION: 0 worst .. 3 best
    float wiggle = 0;     // PART_VALUEWIGGLE: this part's price offset (about -0.1 .. 0.1)
    bool bolted = true;   // bolts in (only for parts on a car)
    uint32_t bolts_out = 0;  // bolts taken out, one bit per PD_BOLT (only for parts on a car)
    // Enhanced wheels (src/stance.h): a tire's size (0 Stock, 1 Big, 2 Huge) and width (Wide), for parts that
    // "sizes"; the library part a class kit came from, so it can go on another vehicle of its class ("" none).
    int size = 0;
    bool wide = false;
    std::string lib;
};

// Spare parts kept for one car model (PBANK_).
struct PartsBank {
    int car_id = -1;
    std::vector<OwnedPart> bin;   // PBANK_INBINPART: in the workshop's parts bin
    std::vector<OwnedPart> yard;  // PBANK_INYARDPART: left at the junkyard
    bool kit = false;             // Enhanced: the yard has had the model's parts kit stock parts put out (junkyard.h)
};

// Enhanced StoreRoom (storeroom.h): a spare part kept on the shelves, of any car model. stored_at: jobs paid when it
// went in (for "22 jobs ago"); from: how it came ("bin", "catalog", "junkyard", "trade", "leftover"); keep: the
// player's own keep-safe pin (the sell pile's keep? flag is worked out from the part, sellpile::keep_flag).
struct StoredPart {
    OwnedPart part;
    int stored_at = 0;
    std::string from = "bin";
    bool keep = false;
    bool rusted = false;  // E3: picked up rust on the shelf (once)
    int cars = 0;  // H4: Mechanic::career_cars when shelved (a car bought later has a higher career number)
    int job = -1;  // B10: stored from the job car's Parts Bin during this job (Restart takes it back), else -1
    int job_bay = -1;  // the bay that job is in (random jobs share one id); -1 in saves from before 1.4
};
// A StoreRoom note (K3b): something a customer really said in a box the player read ("got a 302 block if you
// trade"). state: 0 open, 1 asked (by phone or Shop Mail), 2 done, 3 faded, 4 an offer waiting (price), 5 no deal.
// job: jobs paid when it was heard; asked: jobs paid when the player phoned or wrote. car_id/part_id: the part.
struct StoreNote {
    std::string who, text, part;
    int job = 0, state = 0;
    std::string reply;
    int car_id = -1, part_id = -1, asked = 0, price = 0;
    bool fresh = false;  // a reply came in that the player hasn't seen on the sheet yet
};

// Enhanced parts wishlist (wishlist.h): a part the player starred, any car model. told: where it was last
// reported found (a paper tag), so the same find is not told twice.
struct WishPart {
    int car_id = -1, part_id = -1;
    std::string told;
};

// Enhanced sell pile (sellpile.h): a spare part set aside to sell in one go. keep_ok: the player said "sell it
// anyway" to a part the keep? check flags (rare).
struct SellItem {
    OwnedPart part;
    bool keep_ok = false;
    int job = -1;  // put there from the bin during this job: RESTART / walking out takes it back (storeroom::restart_job)
    int job_bay = -1;  // the bay that job is in (random jobs share one id); -1 in saves from before 1.4
};

// Enhanced JunkYard (yardstock.h): one wreck in the rows, any model or type. parts: what nobody has pulled yet.
// arrived: the restock it came in with (Mechanic.yard_stamp), for the "new" tag. rare: a rare find (J7).
struct YardWreck {
    int car_id = -1;
    int slot = 0;  // row * yardstock::kPerRow + place in the row
    int arrived = 0;
    bool rare = false;
    std::vector<OwnedPart> parts;
};

// Enhanced vehicle logbook (logbook.h, gap check C4): one line of a vehicle's history. day: the game day
// (calendar.h) it happened, 0 = before you owned it (past owners). kind: owner, bought, reward, work, paint,
// dyno, auction.
struct LogEntry {
    int day = 0;
    std::string kind, text;
};
// What the vehicle looked like when its logbook was last written (logbook::sync compares against it).
struct LogSnap {
    bool set = false;
    std::vector<std::array<int, 4>> parts;  // part id, condition, tire size, wide
    int paint = 0, paint2 = -1, finish = 0, worn = 0, frame = -1, dyno_best = 0;
    std::string style;
};

// A car the mechanic owns (CAR_).
struct OwnedCar {
    int car_id = -1;              // CAR_ID: CD_ID of the model
    bool in_workshop = false;     // CAR_ISTOP: the car on the workshop floor (others wait in the lot)
    int repair_time = 0;          // CAR_REPAIRTIME: seconds worked on it
    float repair_cost = 0;        // CAR_REPAIRCOST: money spent on it
    float purchase_cost = 0;      // CAR_PURCHASECOST
    int career_num = 0;           // CAR_CAREERNUM: the mechanic's nth car
    int paint = 0;                // CAR_PAINTONTEX: index into the paint chart
    int finish = 0;               // Enhanced paint finish: 0 the original's gloss, 1 metallic, 2 pearl, 3 matte, 4 metalflake
    int worn = 0;                 // Enhanced: how aged the paint is, 0 fresh, 1 worn, 2 weathered, 3 rusty
    CarLook look;
    std::string style;            // Enhanced: the last paint style put on (PaintTex::style_name, "Donor Panels"), "" none                 // Enhanced: rim color, strips, blackout, tint, engine bay, underglow ("look")
    int paint2 = -1, paint3 = -1; // Enhanced: the second and third paint colors (stripes, styles; chart index, -1 = not set)
    int frame = -1;               // Enhanced, bikes: the frame's powder-coat color (paint chart index), -1 = as built
    bool job_car = false;         // a customer's car (not the mechanic's to sell)
    bool complete_shown = false;  // the "Car Complete" message was shown for it
    // Enhanced: the workshop view last used on this car (view_dist 0 = never looked at, start from the default view)
    float view_yaw = 0, view_pitch = 0, view_dist = 0;
    int view_tab = 0;
    bool kit = false;             // Enhanced parts kit: made with the kit's parts, or given the missing stock ones
    bool for_sale = false;        // Enhanced: marked For Sale in the lot (private buyers, buyers.h)
    int parked = 0;               // Enhanced: jobs paid while it sat in the lot (dust on the Updated lot)
    int towed_by = 0;             // Enhanced: hitched behind the own car with this career number (hitch.h), 0 = not
    DynoSheet dyno;               // Enhanced: its last dyno sheet (dyno.h); hp -1 = never on the dyno
    int dyno_runs = 0;            // Enhanced: pulls it has made on the dyno, and its best peak ever (0 = none)
    int dyno_best = 0;
    std::vector<OwnedPart> parts; // CAR_PART: fitted parts
    int show_trophies = 0;        // Enhanced car shows (carshow.h): trophies won (1st-3rd in class) and its best score
    int show_best = 0;
    int parked_bay = -1;          // Enhanced shop growth: the bay (0-based) whose floor it waits on while you work another bay, -1 none
    std::vector<LogEntry> log;    // Enhanced vehicle logbook (logbook.h), oldest first
    LogSnap log_snap;
};

// Enhanced shop growth (bills.h): what the shop owes and how late it is.
struct ShopBills {
    float owed = 0;
    int late_since = 0;           // game day the first unpaid bill fell due, 0 none
    bool fee_charged = false, power_cut = false, seized = false, meeting = false;
    bool last_chance_used = false;  // Owner mode: the bank's one last loan
    float loan = 0;               // left to pay back on it (a share of each fee)
    bool over = false;            // Owner mode: the shop went under for good
    int fresh_starts = 0;         // Standard mode: times started over
};

// Enhanced shop growth (shopbays.h): a job left waiting in a bay you are not standing in.
struct BayJob {
    int job = -1;
    nlohmann::json random_job;
    float spent = 0;              // money spent on it so far (RESTART refunds this much)
    std::vector<OwnedPart> start_bin;
    int start_time = 0;
    int paint = -1, worn = -1, finish = -1, style = -1;
    std::vector<std::array<int, 2>> decals;
};

struct Mechanic {
    static constexpr float kStartCash = 5000.0f;  // a new mechanic's cash (0x430cd8)
    static constexpr int kMaxSlots = 10;          // rows on the sign-in screen
    static constexpr int kLotSize = 12;           // parking places in the car lot

    int slot = 0;                 // MECH_ID: sign-in row, also the save file number
    std::string name;             // MECH_NAME
    int skill = 0;                // MECH_SKILLINDEX: 0 Learning .. 4 Mekada
    float cash = kStartCash;      // MECH_CASH
    int career_cars = 0;          // MECH_TOTALCAREERAUTOS
    int work_time = 0;            // MECH_TOTALWORKTIME, seconds
    int last_car_num = 0;         // MECH_LASTAUTONUM
    int job_request = 0;          // MECH_AUTOJOBREQUEST
    int job = -1;                 // the job being worked on (its car is the one marked job_car), -1 = none
    float job_spent = 0;          // what this job's parts and repairs cost, less scrap sold (budget check, RESTART refund)
    float job_start_cash = 0;     // cash and parts bin when the job began, for RESTART
    std::vector<OwnedPart> job_start_bin;
    nlohmann::json random_job;    // the random customer job being worked on (jobgen), null when none
    // Enhanced career (career.h; not in the original's saves): random jobs paid in all, since the last story
    // job, and the roll that sets how many random jobs come before the next story customer.
    int random_done = 0;
    int random_since_story = 0;
    float story_roll = 0;
    int rumour_act = -1;          // the last Chapter 2 act whose "who's hiring" line was told (once per act)
    bool chapter2_opened = false; // the Chapter 2 opening note was shown
    bool chapter3_opened = false; // the Chapter 3 ("Two Wheels") opening note was shown
    bool chapter4_opened = false; // the Chapter 4 ("Mud Season") opening note was shown
    bool chapter5_opened = false; // the Chapter 5 ("Big Rigs") opening note was shown (and the semis opened)
    int jobs_since_special = 10;  // random jobs since the last special customer (they never come close together)
    int jobs_since_car = 0;       // jobs paid since the last reward car (they never come close together)
    int lot_spaces = 0;           // Enhanced bigger lot (L9): spaces bought in the second row, 0..12 in fours
    int lot_size(bool enhanced) const { return kLotSize + (enhanced ? lot_spaces : 0); }
    // Enhanced StoreRoom (storeroom.h): 0 not bought yet, else the shelving step (1 corner rack .. 5 full shed); the
    // parts on the shelves; low_shelves 0..4 = quarters of the space set aside for big parts (the rack setup
    // slider); racks = where each rack stands on the floor plan (x, y in plan cells, turned 0/1); notes heard.
    int store_level = 0;
    std::vector<StoredPart> store;
    std::vector<StoredPart> job_taken;  // shelf parts taken into an open job's Parts Bin: RESTART puts them back on the shelf
    int store_low = 2;
    std::vector<std::array<int, 3>> store_racks;
    std::vector<StoreNote> store_notes;
    std::vector<YardWreck> wrecks;  // Enhanced JunkYard rows (yardstock.h)
    int truck_bays = 4;  // Enhanced Truck Yard bays (truckyard.h): 4 at start, +2 up to 10
    std::vector<int> show_cars;  // Showroom (showroom.h): career number on each platform, 0 = empty
    std::vector<std::pair<int, int>> ty_sold;  // Truck Yard used rigs bought: (stall id, calendar day), empty a week
    int yard_jobs = 0;   // paid jobs since the yard last restocked
    int yard_stamp = 0;  // restocks so far (a wreck's arrived)
    int yard_seen = 0;   // the restock the player last walked the yard after (new tags)
    int yard_day = 0;    // yardstock::YardDay rolled at the last restock
    std::vector<WishPart> wishlist;  // Enhanced parts wishlist (wishlist.h), shared by the JunkYard, Auction, sell pile asks and StoreRoom
    std::vector<SellItem> sell_pile;  // Enhanced sell pile (sellpile.h), any car models, at most sellpile::kCap
    int jobs_since_diag = 3;
    nlohmann::json diag_comeback;  // Enhanced: a diagnose customer coming back ({"wait": jobs, "job": job json}), null none      // Enhanced: random jobs since the last diagnose job (diagnose.h)
    int jobs_since_buyer = 0;     // Enhanced: jobs paid since the last private buyer came by (buyers.h)
    nlohmann::json talk;          // Enhanced customer talk memory (talk::State): lines heard, people met, follow-ups
    nlohmann::json buyer_deal;    // a buyer waiting for a change on one of the cars (BuyerOffer), null when none
    int story_cars = 0;           // reward cars from Chapter 2 payoffs (two at most)
    int reward_cars = 0;          // reward cars of any kind
    int job_worn = -1;            // the finish the job car was last sprayed with this job (0 fresh .. 3 rusty; -1 none)
    int job_paint = -1;
    int job_finish = -1, job_style = -1;  // Enhanced: the finish and paint style put on the job car this job (-1 none)
    std::vector<std::array<int, 2>> job_decals;  // stickers put on the job car: decal id, part id (-1 unknown)
    int job_start_time = 0;       // work_time when the job came in (deadline extras)           // the color last sprayed over the whole job car (Body Paint, whole-car brush)
    std::vector<std::array<float, 3>> my_colors;  // Enhanced color mixer: My Colors, oldest first (at most 12)
    std::vector<std::string> paints;  // extra paint colors unlocked by story rewards (ExtraPaint keys)
    std::vector<std::string> unlocks; // other unlocks ("decal:pit_crew", "finish:pearl"), kept for good
    std::vector<std::string> new_unlocks;  // unlocks not yet seen in the catalog (NEW tag)
    // Garage Records (Enhanced, records.h): running counts ("earned", "cars_sold", ...) and dates ("since").
    std::map<std::string, double> stats;
    std::map<std::string, std::string> dates;
    // Enhanced shop growth (shopbays.h, calendar.h): bays built, the bay you are in, the other bays' jobs;
    // the last game day the calendar ran its hooks for and the PC month it last saw.
    ShopBills bills;
    std::vector<Staff> staff;  // Enhanced shop growth (staff.h): crew, managers and drivers on the payroll
    nlohmann::json crew;       // crew.h: Help Wanted replies, hires' bay work, former crew
    nlohmann::json money;      // economy.h: the weekly In and Out sheets (Records)
    nlohmann::json haul;       // haul.h: the Haul Board, rigs on the road, who drives what, the week's tally
    nlohmann::json office;     // office.h: the office PC's Inbox, Control Panel and auction listing
    bool owner = false;  // Owner mode (G19): the shop can go under for good; picked when the mechanic is made
    int bays = 1;
    int bay = 0;
    int bike_bay = -1;  // shopbays.h: the bike side bay's index (G9), -1 none
    std::vector<BayJob> bay_jobs;
    int cal_day = 0;
    int cal_pc_month = 0;
    bool sandbox = false;  // a Legend's free-build garage (separate save in mechanics/sandbox): money never runs out
    std::vector<DynoBest> pull_wall;  // D4 pull night: the best tractor pulls (dyno.h kPullWall)
    std::vector<DynoBest> dyno_wall;  // Enhanced dyno bay: the best sheets run in this shop (dyno.h), best first
    std::vector<std::string> titles;  // titles earned in Chapter 2, newest last (shown on the sign-in screen)
    std::string shown_title;          // Enhanced: the title the player picked to wear ("" = the best earned, see title_on_show)
    int own_car_count() const;    // cars the mechanic owns (customers' cars left out)
    std::vector<OwnedCar*> lot_cars();  // own cars waiting in the lot (not on the workshop floor; a car hitched
                                        // behind another in the lot rides with it and is left out, hitch.h)
    std::array<uint32_t, 64> completed_jobs{};  // MECH_COMPLETEDJOBS: one bit per job number
    std::vector<PartsBank> banks; // MECH_PARTSBANK
    std::vector<OwnedCar> cars;   // MECH_AUTO
    std::vector<OwnedDecal> decals;  // MECH_DECAL: stickers left

    int completed_job_count() const;
    bool job_done(int n) const;
    void set_job_done(int n);

    PartsBank& bank(int car_id);  // made when missing
    OwnedCar* workshop_car();     // the car on the workshop floor, or nullptr

    // The original's skill check (0x461467): moves up one level at a time when the mechanic reaches 9 or
    // 20 completed jobs, $15,000 / $35,000 / $120,000 cash, or more than 4 / 10 cars. Returns the
    // message to show ("Congratulations! ..."), or nothing when the level stays.
    std::optional<std::string> check_skill_advance();
    // Moves up through the levels reached (index 1..4), one step at a time like the original, with its message.
    std::optional<std::string> advance_skill(const std::array<bool, 5>& reached);

    nlohmann::json to_json() const;
    static std::optional<Mechanic> from_json(const nlohmann::json& j);
    // Reads an original .mek save converted to the tagged tree (tools/convert_tagged.py).
    static std::optional<Mechanic> from_tagged(const nlohmann::json& tree);
};

// "1:02:03" style total time (the original's short format "%02i:%02i:%02i" from seconds).
// "2 hours and 5 minutes and 1 second" (0x40ba61 in text mode; hours / minutes left out when 0).
std::string format_time_words(int seconds);
std::string format_time(int seconds);
// "$3,674.99"
std::string format_cash(float cash);

// The sign-in roster: one save file per slot in <userdir>/mechanics/.
class Roster {
public:
    explicit Roster(std::filesystem::path dir) : dir_(std::move(dir)) {}
    void load();                                   // reads every slot's save
    const std::optional<Mechanic>& at(int slot) const { return slots_[size_t(slot)]; }
    std::optional<Mechanic>& at(int slot) { return slots_[size_t(slot)]; }
    // Makes a new mechanic in the slot (must be empty) and saves it.
    Mechanic* create(int slot, const std::string& name);
    bool save(const Mechanic& m) const;
    void remove(int slot);                         // deletes the save
    std::filesystem::path file(int slot) const { return dir_ / (std::to_string(slot) + ".json"); }
    const std::string& error() const { return error_; }
    // Save safety (gap check P4): a save that won't read is set aside as <slot>.json.damaged and the newest good
    // copy is loaded instead (<slot>.json.prev, the save before the last one, then autosaves and save slots).
    // One line per slot that was rescued this load, for a message at sign-in.
    const std::vector<std::string>& recovered() const { return recovered_; }
    void clear_recovered() { recovered_.clear(); }

private:
    bool rescue(int slot);
    std::filesystem::path dir_;
    std::vector<std::string> recovered_;
    std::array<std::optional<Mechanic>, Mechanic::kMaxSlots> slots_;
    mutable std::string error_;
};

// Keeps a typed name to what the sign-in font can draw (letters, digits, a few symbols), at most 20 long.
// RESTART's money: Overhauled gives back what this job cost (job_spent), so other money since (crew pay, a sale)
// stays; Classic puts cash back to what it was when the job began, as the 1999 game did. Starts the job's
// spending over either way.
void restart_job_cash(Mechanic& m, bool overhauled);

std::string clean_mechanic_name(const std::string& s);

// Titles (Fett: never take one away): every title earned stays. The one on the sign-in screen is the player's pick,
// else the most special earned (rare drops like "The Car Whisperer" first), the newest among equals.
int title_rank(const std::string& title);
std::string title_on_show(const Mechanic& m);

}  // namespace gh
