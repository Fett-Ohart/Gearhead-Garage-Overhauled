// Garage Records (Enhanced, not in the original): a mechanic's running counts and dates, the lines the
// Records page shows, and the mechanic's photos from the Camera button.
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace gh {

struct Mechanic;

// Counts kept in Mechanic::stats. add_stat adds; best_stat keeps the largest value seen.
void add_stat(Mechanic& m, const std::string& key, double by = 1);
void best_stat(Mechanic& m, const std::string& key, double value);
double stat(const Mechanic& m, const std::string& key);
// Sets a date once (the first time something happened); later calls leave it alone.
void first_date(Mechanic& m, const std::string& key, const std::string& date);
std::string date_today();  // "Dec 12 2026"

// The Stats page: label, value. photos = how many photos the mechanic has.
std::vector<std::pair<std::string, std::string>> stat_lines(const Mechanic& m, size_t photos);

// userdir/SnapShots/<mechanic name, with / \ : . made _>.
std::string photo_dir(const std::string& userdir, const std::string& mechanic_name);
// The .png files in dir, oldest number first (000.png, 001.png, ... 1000.png).
std::vector<std::string> list_photos(const std::string& dir);

}  // namespace gh
