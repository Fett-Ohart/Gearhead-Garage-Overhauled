// Enhanced game calendar (shop growth G7, holiday B1): a day count that moves with play time (never while the
// game is closed or paused), weeks of 7 days and shop months of 28 days for bills and wages, and the PC's date
// for holidays and the top bar. Original mode never calls any of this.
#pragma once

#include <functional>
#include <string>

#include "mechanic.h"

namespace gh::cal {

constexpr int kDaySeconds = 8 * 60;  // one game day per 8 minutes of work time
constexpr int kWeekDays = 7;
constexpr int kMonthDays = 28;       // a shop month: rent and loan payments

// The game day, 1 on a new career.
int day(const Mechanic& m);
// Classic, practice and sandbox play: move the calendar along without running the day hooks, so switching back
// to Overhauled doesn't bill every missed day at once.
void skip(Mechanic& m);
// Day of the week 1..7 and the shop month (1-based) the day falls in.
int weekday(int day);
int month(int day);
// The PC's date.
struct Date { int year = 2000, month = 1, day = 1; };
Date date();
std::string month_name(int month);  // "Dec"

// Hooks run by tick(): each gets the mechanic and the new day. on_new_week runs on days 8, 15, ...;
// on_new_month on days 29, 57, ...; on_pc_month when the PC's month has changed since the last tick.
using Hook = std::function<void(Mechanic&, int)>;
void on_new_day(Hook h);
void on_new_week(Hook h);
void on_new_month(Hook h);
void on_pc_month(Hook h);
void clear_hooks();  // tests

// Call after work time moves: runs the hooks for every day passed since the last call (Mechanic::cal_day).
// Returns the number of new days.
int tick(Mechanic& m);
// As tick, with the PC month given (tests).
int tick(Mechanic& m, int pc_month);

}  // namespace gh::cal

namespace gh {
// The top bar's date: "Day 12 · Dec 14" (UTF-8 middle dot).
std::string calendar_label(const Mechanic& m);
}
