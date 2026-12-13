// Enhanced, secret: "Shafted by Santa". Very rarely, a December Sleigh job finished in the small hours ends with
// Santa taking the Sleigh back in the night without paying (a note on the lot, the secret badge). A few jobs later
// he makes up for it: the Krampus Sleigh turns up in the lot with a blushing apology, and the naughty Sleigh parts
// (tools/parts/spec_santa_naughty.py), stickers and paints open for good, for every mechanic on this computer
// (Settings secrets).
#pragma once

#include <string>
#include <vector>

namespace gh {

class Auto;
struct Mechanic;
struct Settings;

namespace naughty {

constexpr const char* kSecret = "naughty_sleigh";          // Settings::secrets
constexpr const char* kDecalUnlock = "decal:naughty_sleigh";  // the eight naughty stickers
constexpr int kJobsUntilSorry = 3;                         // jobs after the night pickup before the apology
constexpr float kChance = 1.0f / 40.0f;

// The naughty parts of Santa's Sleigh, hidden from the catalog until the secret is open.
const std::vector<int>& part_ids();
// The Krampus Sleigh's own parts (Krampus set + chrome rails) and what they replace.
const std::vector<int>& krampus_fit();
const std::vector<int>& krampus_remove();
// The six naughty paints (paint.h extra_paints keys).
const std::vector<std::string>& paints();
const char* krampus_paint();
// Turns a Sleigh into the Krampus Sleigh: the Krampus parts go on (in the given condition), whatever shares a
// spot with them comes off. Parts the car doesn't list are skipped. Returns how many went on.
int make_krampus(Auto& a, int condition = 3);

// Does Santa take the Sleigh tonight? Sleigh job (car 1225), December, 0:00-3:59 on the computer's clock, the
// mechanic hasn't had it happen before (badge stat), not a sandbox, and the roll comes under kChance.
bool takes_it(const Mechanic& m, int car_id, int month, int hour, float roll);
// Marks it happened (stat "shafted_by_santa" and when the apology is due).
void mark_taken(Mechanic& m);
// The apology is due (the Krampus Sleigh not given yet and enough jobs since).
bool sorry_due(const Mechanic& m);
void mark_sorry(Mechanic& m);

// The two notes. pick: 0..1, chooses the version.
std::string tab_note(float pick);
std::string sorry_note(float pick);

bool open(const Settings& s);
void open_for_good(Settings& s);
// Gives a mechanic what the open secret brings (the stickers' unlock, the paints); true if anything was added.
bool grant(Mechanic& m);

}  // namespace naughty
}  // namespace gh
