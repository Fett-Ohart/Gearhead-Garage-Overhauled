// Enhanced vehicle logbook (gap check C4, not in the original): every vehicle the player owns keeps its story.
// Past owners are written when it arrives; after that the logbook writes itself from what changed on the
// vehicle (parts fitted, fixed up or taken off, tires, paint, a new dyno best) whenever it leaves the Workshop,
// plus how it came to you and its trips to the auction. A full logbook adds a little to what it sells for.
//
// The data lives on OwnedCar (log, log_snap in mechanic.h). Screens only ask this file for text (card_lines,
// rows, summary), so any layout or UI style can draw it where it likes.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "mechanic.h"

namespace gh::logbook {

constexpr size_t kMaxEntries = 80;   // oldest of your own entries drop off past this (past owners always stay)
constexpr int kMaxOwners = 3;        // past owners written for a vehicle
constexpr int kFullEntries = 4;      // entries of your own work that make a full logbook
constexpr float kBonusPerEntry = 0.01f;  // resale: +1% per entry of your work, up to kFullEntries

// Names the logbook needs from the game: a part's name, a paint color's name ("" when unknown).
struct Namer {
    std::function<std::string(int car_id, int part_id)> part;
    std::function<std::string(int paint)> paint;
};

// The past owners for a vehicle of this class ("muscle", "work"... talk/vehicles.txt classes; "" any) and
// model year (0 = not known), up to this year. Same seed, same story. Each line: "1967 to 1975: ...".
std::vector<std::string> past_owners(const std::string& cls, int year, int now_year, uint32_t seed);

// Starts the logbook of a vehicle that has just become the player's: its past owners, then how it came
// ("Bought at auction for $1,200."), and takes the snapshot later changes are measured from.
void start(OwnedCar& c, int day, const std::vector<std::string>& owners, const std::string& how);

// Adds one entry (kind as LogEntry). Keeps the logbook at kMaxEntries.
void add(OwnedCar& c, int day, const std::string& kind, const std::string& text);

// The vehicle as it stands, for later comparison.
LogSnap snap_of(const OwnedCar& c);
// True when the vehicle has changed since the logbook was last written (nothing to name needed).
bool pending(const OwnedCar& c);
// What changed since then, as entries (work, paint, dyno; none when nothing did). Does not write them.
std::vector<LogEntry> changes(const OwnedCar& c, int day, const Namer& names);
// Writes the changes into the logbook and takes a new snapshot. A vehicle without a snapshot just gets one.
// Returns the number of entries added.
int sync(OwnedCar& c, int day, const Namer& names);

// Entries of the player's own work (work, paint, dyno), plus one for unwritten changes.
int own_work(const OwnedCar& c);
int past_owner_count(const OwnedCar& c);
// What the logbook adds to the sale price: 1.00 to 1.04.
float resale_factor(const OwnedCar& c);
bool full(const OwnedCar& c);

// "Day 12", or "Before you" for past owners.
std::string when(const LogEntry& e);
// One line about the logbook: "Logbook: 2 owners before you, 5 entries" (+ " (full)").
std::string summary(const OwnedCar& c);
// Short lines for a hover card: the summary, then the newest entries (at most n), each "Day 12: ...".
std::vector<std::string> card_lines(const OwnedCar& c, int n);
// Rows for a full logbook page, newest first: when, text. Past owners last, oldest at the bottom.
std::vector<LogEntry> rows(const OwnedCar& c);

}  // namespace gh::logbook
