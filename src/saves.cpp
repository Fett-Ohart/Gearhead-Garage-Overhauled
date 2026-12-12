#include "saves.h"

#include <cstdio>
#include <ctime>
#include <fstream>
#include <system_error>

#include <nlohmann/json.hpp>

#include "u8path.h"

namespace gh {
namespace fs = std::filesystem;

namespace {
fs::path save_dir(const std::string& mech_dir, int row, const std::string& id) {
    return u8path(mech_dir) / "saves" / std::to_string(row) / u8path(id);
}
bool paint_of_row(const fs::path& p, int row) {  // paint/<row>-<n>.png or <row>-job.png
    const std::string n = u8str(p.filename()), pre = std::to_string(row) + "-";
    return n.rfind(pre, 0) == 0 && p.extension() == ".png";
}
// Copies the live save of the row into dst (made fresh). The json first: no json, no copy.
bool copy_live_to(const std::string& mech_dir, int row, const fs::path& dst) {
    std::error_code ec;
    const fs::path live = u8path(mech_dir) / (std::to_string(row) + ".json");
    if (!fs::exists(live, ec)) return false;
    const fs::path tmp = dst.parent_path() / (u8str(dst.filename()) + ".new");
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp / "paint", ec);
    if (ec || !fs::copy_file(live, tmp / "save.json", fs::copy_options::overwrite_existing, ec)) { fs::remove_all(tmp, ec); return false; }
    for (fs::directory_iterator it(u8path(mech_dir) / "paint", ec), end; !ec && it != end; it.increment(ec))
        if (paint_of_row(it->path(), row)) fs::copy_file(it->path(), tmp / "paint" / it->path().filename(), fs::copy_options::overwrite_existing, ec);
    ec.clear();
    fs::remove_all(dst, ec);
    fs::rename(tmp, dst, ec);
    return !ec;
}
}  // namespace

const std::vector<std::string>& save_ids() {
    static const std::vector<std::string> ids = {"auto1", "auto2", "auto3", "slot1", "slot2", "slot3"};
    return ids;
}

std::vector<SaveInfo> list_saves(const std::string& mech_dir, int row) {
    std::vector<SaveInfo> out;
    for (const auto& id : save_ids()) {
        SaveInfo si;
        si.id = id;
        const fs::path d = save_dir(mech_dir, row, id);
        std::ifstream f(d / "save.json");
        if (f) {
            auto j = nlohmann::json::parse(f, nullptr, false);
            if (j.is_object()) {
                si.exists = true;
                si.cash = j.value("cash", 0.0f);
                si.skill = j.value("skill", 0);
                std::ifstream inf(d / "info.json");
                auto info = inf ? nlohmann::json::parse(inf, nullptr, false) : nlohmann::json();
                si.when = info.is_object() ? info.value("when", std::string()) : std::string();
            }
        }
        out.push_back(si);
    }
    return out;
}

bool save_copy(const std::string& mech_dir, int row, const std::string& id, const std::string& when) {
    std::error_code ec;
    const fs::path d = save_dir(mech_dir, row, id);
    fs::create_directories(d.parent_path(), ec);
    if (!copy_live_to(mech_dir, row, d)) return false;
    std::ofstream(d / "info.json") << nlohmann::json{{"when", when}}.dump();
    return true;
}

bool autosave(const std::string& mech_dir, int row, const std::string& when) {
    std::error_code ec;
    for (int i = kAutoSaves; i > 1; --i) {  // auto2 -> auto3, auto1 -> auto2
        const fs::path from = save_dir(mech_dir, row, "auto" + std::to_string(i - 1));
        const fs::path to = save_dir(mech_dir, row, "auto" + std::to_string(i));
        if (!fs::exists(from, ec)) continue;
        fs::remove_all(to, ec);
        fs::rename(from, to, ec);
    }
    return save_copy(mech_dir, row, "auto1", when);
}

bool load_copy(const std::string& mech_dir, int row, const std::string& id) {
    std::error_code ec;
    const fs::path d = save_dir(mech_dir, row, id);
    if (!fs::exists(d / "save.json", ec)) return false;
    const fs::path live = u8path(mech_dir) / (std::to_string(row) + ".json");
    if (!fs::copy_file(d / "save.json", live, fs::copy_options::overwrite_existing, ec)) return false;
    const fs::path paint = u8path(mech_dir) / "paint";
    fs::create_directories(paint, ec);
    std::vector<fs::path> old;
    for (fs::directory_iterator it(paint, ec), end; !ec && it != end; it.increment(ec))
        if (paint_of_row(it->path(), row)) old.push_back(it->path());
    for (const auto& p : old) fs::remove(p, ec);
    ec.clear();
    for (fs::directory_iterator it(d / "paint", ec), end; !ec && it != end; it.increment(ec))
        fs::copy_file(it->path(), paint / it->path().filename(), fs::copy_options::overwrite_existing, ec);
    return true;
}

std::string save_time_now() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
    if (const std::tm* lt = std::localtime(&t)) tm = *lt;  // only the main thread calls this
    static const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const int h = tm.tm_hour % 12 == 0 ? 12 : tm.tm_hour % 12;
    char buf[48];
    std::snprintf(buf, sizeof buf, "%s %d  %d:%02d %s", months[tm.tm_mon], tm.tm_mday, h, tm.tm_min, tm.tm_hour < 12 ? "AM" : "PM");
    return buf;
}

}  // namespace gh
