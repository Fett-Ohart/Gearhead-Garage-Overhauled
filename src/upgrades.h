// What aftermarket parts are worth to the player (Enhanced only; not in the original): a resale markup for fitted
// upgrades in good shape, three performance scores per car (horsepower, handling, looks) that auction buyers and
// some customers care about, and the way a stock car takes an upgrade (which stock parts it replaces).
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "autocar.h"
#include "cardef.h"

namespace gh {

// --- Resale -------------------------------------------------------------------------------------------------------
// How much over its catalog price (cost_max) a fitted aftermarket part sells for: by kind, engine 35%, running gear
// 25%, body 20%, small trinkets (under $50) 10%; full at Excellent, 40% of it at Good, nothing below. Stock parts 0.
float aftermarket_markup(const PartDef& d, int condition);
// A fitted part's worth on a car for sale. enhanced false (or a stock part, or a poor one) = part_value, as always.
float resale_value(const PartDef& d, int condition, float wiggle, bool enhanced);
// car_value with the markup (enhanced false = car_value).
float car_resale_value(const Auto& car, bool enhanced);

// --- Performance scores ---------------------------------------------------------------------------------------------
// comfort: -1 unless the vehicle has inside parts (campers, RVs: CarDef.interior); then 100 x their health.
// hp: -1 for a type with no engine (a camper), so lines and prices skip it.
struct Perf { int hp = 0, handling = 0, looks = 0, comfort = -1; };
// The car's paint, for its looks: OwnedCar.worn (0 fresh .. 3 rusty) and OwnedCar.finish (0 gloss, 1 metallic,
// 2 pearl, 3 matte).
struct PerfPaint { int worn = 0, finish = 0; };
// A model's factory horsepower: a figure per official car, else worked out from what its stock engine parts cost.
int stock_horsepower(const CarDef& def);
// horsepower = stock hp x engine health + upgrades; handling = 50 x running gear health + upgrades; looks = 40 x body
// health + paint (fresh 20, worn 12, weathered 6, rusty 2; metallic +4, pearl +6, matte +3) + upgrades. Health is
// the average over the region's stock parts of how good each is (or what took its place): Excellent 1, Good 0.9,
// Poor 0.7, Worn Out 0.4, missing 0. Upgrades count by kind (perf_gain) times the same condition factor.
// Handling and looks stay within 0..100.
Perf perf_scores(const Auto& car, const PerfPaint& paint = {});
// Every stock part Excellent, fresh paint.
Perf stock_perf(const CarDef& def);
// What one aftermarket part adds, fitted in Excellent shape: hp (as a share of the stock hp), handling and looks points.
struct PerfGain { float hp = 0; int handling = 0, looks = 0; };
PerfGain perf_gain(const PartDef& d);
// Auction buyers pay more for a car that beats its factory figures: 1 + 0.3 x the hp gain share + 0.003 per handling
// point and 0.003 per looks point over stock, at most 1.15. Never under 1 (worn cars already sell for their parts).
float perf_price_factor(const Perf& now, const Perf& stock);
// "HP 225  Handling 50  Looks 60"; with inside parts "Comfort 80" joins in, and a camper has no HP.
std::string perf_line(const Perf& p);

// --- Upgrades on a stock car ----------------------------------------------------------------------------------------
// The stock parts that come off a stock car for good so the wanted parts (fitted in order) can go on: whatever shares
// a swap bit with them and what sits on that, put back where it still fits. nullopt when they can't all go on or the
// car wouldn't be complete afterwards.
std::optional<std::vector<int>> upgrade_route(const CarDef& def, const std::vector<int>& want);
std::optional<std::vector<int>> upgrade_route(const Auto& stock, const std::vector<int>& want);  // stock: fill_stock(3) car
// The same on any car as it is: the wanted parts fitted (Excellent), what's in their way taken off, what still fits put
// back. False (car unchanged) when they can't all go on.
bool fit_upgrades(Auto& car, const std::vector<int>& want);
// A stock car with the route done and the wanted parts fitted, every part Excellent.
std::optional<Auto> upgraded_car(const CarDef& def, const std::vector<int>& want);
// Tyres and rims (kit ids 1100-1139) by structure: a rim is one with tyres sitting on it.
inline bool wheel_part_id(int id) { return (id >= 1100 && id <= 1139) || (id >= 1150 && id <= 1189); }  // kit wheels + autoparts.h tires, big rims
// "Front Left Chrome 5-Spoke" -> "Chrome 5-Spoke" (the wheel position dropped), else the name as it is.
std::string without_position(const std::string& name);
// The wheel position words of a part name ("Front Left"), or "".
std::string wheel_position(const std::string& name);

}  // namespace gh
