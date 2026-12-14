// Enhanced car shows (gap check N2, "Show and Shine"): a show at the Expo Hall once every shop month (calendar.h),
// on day 21 of it, with a flyer a week before. Each show has a theme that sets what the judges care about most
// (December and October get holiday themes from the PC's date), and two or three classes: Cars and Trucks always,
// plus Bikes, Off-Road or Rigs once their chapter is open. You enter one of your own vehicles per class. Four judges
// score 0-25 each: condition, paint, parts (all original, or custom work on Street Machines night) and performance
// (the dyno sheet: no sheet, and the judges only guess). Twelve show regulars enter too, a little better each month.
// The top three in each class take trophies and prize money; the best class winner takes Best in Show. Wins open
// show stickers and badges, and a trophy car sells for a little more. Original mode and the Sandbox have no shows.
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace gh {
struct Auto;
struct CarDef;
struct Mechanic;
struct OwnedCar;
}

namespace gh::carshow {

enum class Theme { shine, survivor, street, dyno_day, holiday_lights, creep_show };
enum class Cls { cars, trucks, bikes, offroad, rigs };
constexpr int kClasses = 5;
constexpr int kFlyerDay = 14;   // of the shop month: the flyer comes a week ahead
constexpr int kShowDay = 21;    // of the shop month
constexpr int kEntryFee = 100;  // per vehicle
constexpr int kRivals = 3;      // regulars per class

const char* theme_name(Theme t);   // "Show and Shine"
const char* theme_about(Theme t);  // "the judges look hardest at paint and shine"
const char* theme_key(Theme t);    // "shine" (stats, unlock keys)
const char* class_name(Cls c);     // "Cars"

// The show day and flyer day (game days, calendar.h) of show `number` (1 = the first shop month's), and the
// number of the next show on or after `day`.
int show_day(int number);
int flyer_day(int number);
int next_show(int day);

struct Opened { bool bikes = false, offroad = false, rigs = false; };
struct Plan {
    int number = 0, day = 0;
    Theme theme = Theme::shine;
    std::vector<Cls> classes;
    int prize[3] = {0, 0, 0};  // first, second, third (Rigs pay half again)
    int best_in_show = 0;      // on top of the class prize
};
// The same show every time for the same number and PC month.
Plan plan(int number, int pc_month, const Opened& open);
int class_prize(const Plan& p, Cls c, int place);  // place 1..3, else 0
// The flyer: what, when, classes, fee, prize.
std::string flyer_text(const Plan& p);

// The class a vehicle shows in, from its perf class (upgrades.h perf_class): trucks, SUVs and vans are Trucks;
// semis, RVs and campers Rigs; ATVs, side-by-sides, karts, minibikes and buggies Off-Road; bikes and scooters Bikes.
// Trailers don't show (false).
bool class_of(const std::string& perf_class, const std::string& kind_id, Cls& out);

// What the judges look at on one vehicle.
struct Inputs {
    int condition = 0;    // autocar.h condition_percent, 0..100
    int loose = 0;        // parts on but not bolted
    int worn = 0;         // paint 0 fresh .. 3 rusty
    int finish = 0;       // 0 gloss, 1 metallic, 2 pearl, 3 matte, 4 metalflake
    bool styled = false;  // a paint style or two-tone
    int stock = 0, custom = 0;  // fitted stock and aftermarket parts
    int holiday = 0, spooky = 0;  // holiday bolt-ons fitted: Christmas ones, Halloween ones
    int hp = 0, hp_stock = 0;     // hp -1: no engine (comfort counts instead)
    int handling = 0, handling_stock = 0, looks = 0, looks_stock = 0, comfort = -1;
    bool dyno = false;    // a dyno sheet run on it
};
Inputs inputs(const Auto& car, const OwnedCar& c);
// Is this the name of a holiday bolt-on (1 Christmas, 2 Halloween, 3 another holiday's), else 0.
int holiday_part(const std::string& part_name);

struct Score {
    float condition = 0, paint = 0, parts = 0, perf = 0, bonus = 0;  // 0..25 each; bonus 0..6 (holiday themes)
    int total = 0;                                                   // 0..100
    bool guessed = false;  // no dyno sheet: the performance judge guessed low
};
Score judge(const Inputs& in, Theme t);
// The parts judge's heading for the theme: "Original Parts" or "Custom Work".
const char* parts_heading(Theme t);

// The show regulars: name, the class they like to bring and how good they are (0..2).
struct Regular { const char* name; Cls likes; int skill; };
const std::vector<Regular>& regulars();

struct Entrant {
    std::string who;         // "You" or a regular's name
    std::string folder;      // the vehicle (CarInfo folder)
    std::string vehicle;     // its name
    int car_num = -1;        // the player's: OwnedCar::career_num
    Cls cls = Cls::cars;
    Score score;
    int place = 0;           // 1.. within its class
    bool player() const { return car_num >= 0; }
    // the rival's paint (chart index) and finish, so the hall shows the same car each time it comes up
    int paint = 0, finish = 0;
};
// The regulars entering a class (kRivals of them, those who like the class first) with their scores: a little
// better every month, up to about the mid 90s. rnd: [0, 1).
std::vector<Entrant> rivals(const Plan& p, Cls c, const std::function<float()>& rnd);
// A rival's four scores, built to land near `total` with the theme's weights.
Score rival_score(Theme t, int total, const std::function<float()>& rnd);
// Places within each class (ties: the player's entry ranks below a rival with the same total).
void rank(std::vector<Entrant>& all);
// The best class winner (index into all), or -1.
int best_in_show(const std::vector<Entrant>& all);

struct Result {
    int prize = 0, trophies = 0, wins = 0, entries = 0, fees = 0;
    bool best_in_show = false, sweep = false;
    int best_score = 0;
    std::vector<std::string> unlocks;  // newly opened ("decal:show_first_place")
};
// Books a finished show: prize money (fees already paid), stats, unlocks and each entered car's trophies.
Result record(Mechanic& m, const Plan& p, const std::vector<Entrant>& all);
// The results box text.
std::string results_text(const Plan& p, const std::vector<Entrant>& all, const Result& r);

// What a show trophy car fetches at auction or from a buyer: 3% more for each trophy, at most 5.
float trophy_price_factor(int trophies);

}  // namespace gh::carshow
