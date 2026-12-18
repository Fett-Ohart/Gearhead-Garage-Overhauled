#include "calendar.h"

#include <algorithm>
#include <ctime>
#include <vector>

namespace gh::cal {

namespace {
struct Hooks { std::vector<Hook> day, week, month, pc; };
Hooks& hooks() { static Hooks h; return h; }
}  // namespace

int day(const Mechanic& m) { return 1 + std::max(0, m.work_time) / kDaySeconds; }
int weekday(int d) { return (std::max(1, d) - 1) % kWeekDays + 1; }
int month(int d) { return (std::max(1, d) - 1) / kMonthDays + 1; }

Date date() {
    std::time_t t = std::time(nullptr);
    Date out;
    if (const std::tm* lt = std::localtime(&t)) out = {lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday};
    return out;
}

std::string month_name(int mo) {
    static const char* const names[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    return mo >= 1 && mo <= 12 ? names[mo - 1] : "";
}

void on_new_day(Hook h) { hooks().day.push_back(std::move(h)); }
void on_new_week(Hook h) { hooks().week.push_back(std::move(h)); }
void on_new_month(Hook h) { hooks().month.push_back(std::move(h)); }
void on_pc_month(Hook h) { hooks().pc.push_back(std::move(h)); }
void clear_hooks() { hooks() = {}; }

void skip(Mechanic& m) {
    if (m.cal_day > 0) m.cal_day = std::max(m.cal_day, day(m));
}

int tick(Mechanic& m, int pc_month) {
    const int now = day(m);
    if (m.cal_day <= 0) m.cal_day = now;  // a new career (or a save from before the calendar) starts counting here
    int n = 0;
    while (m.cal_day < now) {
        const int d = ++m.cal_day;
        ++n;
        for (auto& h : hooks().day) h(m, d);
        if (weekday(d) == 1) for (auto& h : hooks().week) h(m, d);
        if ((d - 1) % kMonthDays == 0) for (auto& h : hooks().month) h(m, d);
    }
    if (pc_month >= 1 && m.cal_pc_month != pc_month) {
        const bool first = m.cal_pc_month == 0;
        m.cal_pc_month = pc_month;
        if (!first) for (auto& h : hooks().pc) h(m, now);
    }
    return n;
}

int tick(Mechanic& m) { return tick(m, date().month); }

}  // namespace gh::cal

namespace gh {
std::string calendar_label(const Mechanic& m) {
    const auto d = cal::date();
    return "Day " + std::to_string(cal::day(m)) + " \xC2\xB7 " + cal::month_name(d.month) + " " + std::to_string(d.day);
}
}  // namespace gh
