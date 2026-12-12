// Autosaves and save slots (Enhanced comfort, part 13.5). The game still saves the mechanic as it goes
// (mechanics/<row>.json and mechanics/paint/<row>-*.png); these are copies to go back to:
// mechanics/saves/<row>/<id>/ with id auto1 (newest) .. auto3, made after each finished job, and slot1 .. slot3,
// saved by hand from the Esc menu. Each copy holds the save, the car paint pictures and info.json.
#pragma once
#include <string>
#include <vector>

namespace gh {

struct SaveInfo {
    std::string id;       // auto1..auto3, slot1..slot3
    bool exists = false;
    std::string when;     // "Dec 12  2:31 AM"
    float cash = 0;
    int skill = 0;
};

constexpr int kAutoSaves = 3, kSaveSlots = 3;
const std::vector<std::string>& save_ids();  // auto1..3 then slot1..3

// mech_dir = the mechanics folder. Each returns false (and leaves things as they were where it can) on failure.
std::vector<SaveInfo> list_saves(const std::string& mech_dir, int row);
bool save_copy(const std::string& mech_dir, int row, const std::string& id, const std::string& when);
bool autosave(const std::string& mech_dir, int row, const std::string& when);  // auto1 -> auto2 -> auto3, then auto1
bool load_copy(const std::string& mech_dir, int row, const std::string& id);   // puts the copy back as the live save
std::string save_time_now();  // local time in the "when" style

}  // namespace gh
