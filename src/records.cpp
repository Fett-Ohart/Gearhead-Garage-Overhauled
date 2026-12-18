#include "records.h"

#include "sites.h"

#include "ranks.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <system_error>

#include "achievements.h"
#include "mechanic.h"
#include "skill.h"
#include "u8path.h"

namespace gh {

void add_stat(Mechanic& m, const std::string& key, double by) {
    if (std::isfinite(by)) m.stats[key] += by;
}

void best_stat(Mechanic& m, const std::string& key, double value) {
    if (!std::isfinite(value)) return;
    auto it = m.stats.find(key);
    if (it == m.stats.end() || value > it->second) m.stats[key] = value;
}

double stat(const Mechanic& m, const std::string& key) {
    auto it = m.stats.find(key);
    return it == m.stats.end() ? 0.0 : it->second;
}

void first_date(Mechanic& m, const std::string& key, const std::string& date) {
    if (!date.empty() && !m.dates.count(key)) m.dates[key] = date;
}

std::string date_today() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
    if (const std::tm* lt = std::localtime(&t)) tm = *lt;  // only the main thread calls this
    static const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    char buf[32];
    std::snprintf(buf, sizeof buf, "%s %d %d", months[tm.tm_mon], tm.tm_mday, tm.tm_year + 1900);
    return buf;
}

namespace {
std::string whole(double v) {  // 12,345
    std::string s = std::to_string(std::llround(std::max(0.0, v)));
    for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ",");
    return s;
}
std::string dollars(double v) { return "$" + whole(v); }
std::string hours(int seconds) {
    seconds = std::max(0, seconds);
    const int h = seconds / 3600, mi = seconds / 60 % 60;
    return h ? std::to_string(h) + "h " + std::to_string(mi) + "m" : std::to_string(mi) + "m";
}
}  // namespace

std::vector<std::pair<std::string, std::string>> stat_lines(const Mechanic& m, size_t photos) {
    auto it = m.dates.find("since");
    return {
        {"Skill", skill_level(m.skill).name},
        {"Rank", ranks::name(m)},
        {"Shop", ranks::shop_rank(m)},
        {"Specialties", [&] {
             std::string t;
             for (const auto& sp : ranks::specialties(m)) t += (t.empty() ? "" : ", ") + sp;
             return t.empty() ? std::string("None yet") : t;
         }()},
        {"Time In The Garage", hours(m.work_time)},
        {"Story Jobs Done", whole(m.completed_job_count())},
        {"Customer Jobs Done", whole(m.random_done)},
        {"Cars Worked On", whole(m.career_cars)},
        {"Cars You Own", whole(m.own_car_count())},
        {"Cars Bought", whole(stat(m, "cars_bought"))},
        {"Cars Sold", whole(stat(m, "cars_sold"))},
        {"Titles Earned", whole(double(m.titles.size()))},
        {"Photos Taken", whole(double(photos))},
        {"Money Earned", dollars(stat(m, "earned"))},
        {"Money Spent", dollars(stat(m, "spent"))},
        {"Best Job Pay", dollars(stat(m, "best_job"))},
        {"Best Car Sale", dollars(stat(m, "best_sale"))},
        {"Parts Bought", whole(stat(m, "parts_bought"))},
        {"Parts Repaired", whole(stat(m, "parts_repaired"))},
        {"Parts Scrapped", whole(stat(m, "parts_scrapped"))},
        {"Parts Taken Off", whole(stat(m, "parts_off"))},
        {"Parts Put On", whole(stat(m, "parts_on"))},
        // gap check L3: the newer parts of the game
        {"Badges Earned", whole(badges_earned(m)) + " of " + whole(double(badges().size()))},
        {"Bike Jobs Done", whole(stat(m, "bike_jobs"))},
        {"Off-Road Jobs Done", whole(stat(m, "offroad_jobs"))},
        {"Big Rig Jobs Done", whole(stat(m, "rig_jobs"))},
        {"Holiday Jobs Done", whole(stat(m, "holiday_jobs"))},
        {"Repaints", whole(stat(m, "repaints"))},
        {"Junkyard Parts Bought", whole(stat(m, "yard_parts"))},
        {"Best Dyno Pull", stat(m, "dyno_best") > 0 ? whole(stat(m, "dyno_best")) + " hp" : std::string("None yet")},
        {"Shop Bays", whole(std::max(1, m.bays))},
        {"Bills Paid", dollars(stat(m, "bills_paid"))},
        {"Extra Shops", whole(sites::count_kind(m, "shop"))},
        {"Made By Extra Shops", dollars(stat(m, "shop_profit"))},
        {"Car Shows Entered", whole(stat(m, "shows_entered"))},
        {"Show Trophies", whole(stat(m, "show_trophies"))},
        {"Diagnose Jobs Done", whole(stat(m, "diag_jobs"))},
        {"Diagnoses Spot On", whole(stat(m, "diag_spot_on"))},
        {"Kept Since", it == m.dates.end() || it->second.empty() ? "Today" : it->second},
    };
}

std::string photo_dir(const std::string& userdir, const std::string& mechanic_name) {
    std::string who = mechanic_name.empty() ? "Shots" : mechanic_name;
    for (char& c : who)
        if (c == '/' || c == '\\' || c == ':' || c == '.') c = '_';
#ifdef _WIN32
    // Windows refuses these in folder names, and CON, NUL, AUX, PRN, COM1-9 and LPT1-9 are reserved
    for (char& c : who)
        if (c == '?' || c == '*' || c == '"' || c == '<' || c == '>' || c == '|') c = '_';
    {
        std::string up;
        for (char c : who) up += char(std::toupper((unsigned char)c));
        while (!up.empty() && up.back() == ' ') up.pop_back();
        const bool dev = up == "CON" || up == "NUL" || up == "AUX" || up == "PRN" ||
                         (up.size() == 4 && (up.rfind("COM", 0) == 0 || up.rfind("LPT", 0) == 0) && up[3] >= '1' && up[3] <= '9');
        if (dev) who += "_";
    }
#endif
    return u8str(u8path(userdir.empty() ? "." : userdir) / "SnapShots" / u8path(who));
}

std::vector<std::string> list_photos(const std::string& dir) {
    namespace fs = std::filesystem;
    std::vector<std::pair<long long, std::string>> found;
    std::error_code ec;
    for (fs::directory_iterator it(u8path(dir), ec), end; !ec && it != end; it.increment(ec)) {
        const fs::path& p = it->path();
        std::string stem = u8str(p.stem()), ext = u8str(p.extension());
        for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
        if (ext != ".png" || stem.empty() || stem.size() > 12 ||
            !std::all_of(stem.begin(), stem.end(), [](char c) { return c >= '0' && c <= '9'; }))
            continue;
        found.emplace_back(std::stoll(stem), u8str(p));
    }
    std::sort(found.begin(), found.end());
    std::vector<std::string> out;
    out.reserve(found.size());
    for (auto& f : found) out.push_back(std::move(f.second));
    return out;
}

}  // namespace gh
