// Enhanced dyno (not in the original): a car with a running engine goes on the rollers in the Workshop, pulls to
// redline and prints a dyno sheet: peak horsepower against the factory figure, the power curve, and the handling,
// looks and comfort stars (upgrades.h). The last sheet stays with the car (OwnedCar.dyno): the Car Lot card and the
// Auction show it, and buyers pay a little more for a car with a current sheet. Original mode never shows any of it.
#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "assets.h"
#include "autocar.h"
#include "upgrades.h"

namespace gh {

// What the dyno printed (OwnedCar.dyno). hp -1 = never run.
struct DynoSheet {
    int hp = -1, factory = -1;            // peak at the wheels, as the scores give it, and the model's factory figure
    int handling = 0, looks = 0, comfort = -1;
    int peak_rpm = 0, redline = 0;
    int run = 0;                          // the mechanic's work time (seconds) when it was run, for "latest"
    std::vector<float> curve;             // kDynoPoints samples, 0..1 of hp, from 1000 rpm to redline
    bool ran() const { return hp >= 0; }
};
inline constexpr int kDynoPoints = 48;

// Why the dyno won't run this car, or "" when it will: no engine (a camper), the car isn't complete, or the engine
// won't start (engine_start).
std::string dyno_refusal(const Auto& car);
// The redline and the rpm of peak power for the vehicle's engine type (engine_sound.h engine_type / engine_group):
// diesels low, bikes high.
void dyno_rpm(const CarDef& def, int& peak_rpm, int& redline);
// A run: the scores now, and the curve shaped by the engine type; a worn engine's curve wobbles (seed picks how).
DynoSheet dyno_run(const Auto& car, const PerfPaint& paint, unsigned seed, int work_time);
// The power at a point of the pull (0..1 from 1000 rpm to redline), for drawing the live curve: curve sampled.
float dyno_curve_at(const DynoSheet& s, float x);
// The rpm at a point of the pull, and the torque there (lb-ft): hp x 5252 / rpm, softened at the bottom so it rises to
// its peak well before peak power and falls away after, as on a real sheet.
float dyno_rpm_at(const DynoSheet& s, float x);
float dyno_torque_at(const DynoSheet& s, float x);
// Peak torque and where (sampled along the pull); 0 with no sheet.
int dyno_peak_torque(const DynoSheet& s, int* at_rpm = nullptr);
// The sheet still tells the truth: the car scores what the sheet says (nothing changed since the run).
bool dyno_current(const DynoSheet& s, const Perf& now);
// Buyers trust a current sheet: x1.03 on top of the performance markup (1 with no current sheet).
float dyno_price_factor(const DynoSheet& s, const Perf& now);
// "Dyno 315 hp (stock 225)"; "" with no sheet.
std::string dyno_line(const DynoSheet& s);

// Saved form of a sheet ({} with no sheet), and back (hp -1 when broken: as if never run).
nlohmann::json dyno_to_json(const DynoSheet& s);
DynoSheet dyno_from_json(const nlohmann::json& j);

// The dyno bay's wall of best pulls (Mechanic.dyno_wall): the shop's best sheets, one per vehicle model, the biggest
// gain over the factory figure first (then the most hp).
struct DynoBest {
    int car_id = 0;
    std::string name;
    DynoSheet sheet;
    bool pinned = false;  // PIN TO THE WALL: stays up whatever beats it (taken down only by UNPIN)
};
inline constexpr size_t kDynoWall = 8;
inline constexpr size_t kPullWall = 4;  // D4 pull night: the best tractor pulls, their own row under the board
// Puts a new sheet on the wall when it earns a place; true when the wall changed. Pinned sheets are never pushed off
// (nor replaced by a better pull of the same model).
bool dyno_wall_add(std::vector<DynoBest>& wall, const DynoBest& b);
// The pull-night row (Mechanic.pull_wall): as dyno_wall_add, kept to kPullWall sheets.
bool pull_wall_add(std::vector<DynoBest>& wall, const DynoBest& b);
// PIN TO THE WALL: puts this sheet up pinned (in place of the model's sheet there); false when the wall is all pinned.
bool dyno_wall_pin(std::vector<DynoBest>& wall, const DynoBest& b);
// UNPIN: the model's sheet stays up only while it still earns its place.
void dyno_wall_unpin(std::vector<DynoBest>& wall, int car_id);
// The model's sheet on the wall is pinned.
bool dyno_wall_pinned(const std::vector<DynoBest>& wall, int car_id);
nlohmann::json dyno_wall_to_json(const std::vector<DynoBest>& wall);
std::vector<DynoBest> dyno_wall_from_json(const nlohmann::json& j);

// Pictures for the dyno bay (bay.h): a printed sheet as pinned on the wall (paper, grid, red curve, the peak in big
// digits, a green or red bar for the gain), and the console monitor showing a curve in amber on black.
Image dyno_sheet_picture(const DynoSheet& s, unsigned seed = 0);
Image dyno_screen_picture(const DynoSheet& s);

}  // namespace gh
