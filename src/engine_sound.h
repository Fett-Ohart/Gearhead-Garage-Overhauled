// Enhanced engine sounds (sound refresh): every vehicle has an engine type, and starting it plays a start
// recorded from that kind of engine instead of the one carstart.wav every car shares in the original.
// The new files live only in the pack's hd/ folder (hd/sound/engine/<type>_<kind>_<a..h>.wav), so they play
// in Enhanced mode only; anything missing falls back to the original sounds.
#pragma once

#include <string>
#include <vector>

#include "assets.h"
#include "audio.h"
#include "autocar.h"
#include "jobs.h"

namespace gh {

// The vehicle's engine type: car.json "engine" if set, else the official car's type by its folder
// (they keep their car.json untouched), else "" (no engine sounds of its own).
std::string engine_type(const CarDef& def);
// Every engine type there are sounds for, for the Model Creator's engine choice (cars first, then bikes).
const std::vector<std::string>& engine_types();
// The name shown for an engine type ("v8_modern" -> "Modern V8"); the type itself if unknown.
std::string engine_type_name(const std::string& type);
// Average condition of the fitted engine parts, 0 worst .. 3 best (3 if none).
float engine_condition(const Auto& car);

// The sound for starting the car (path as Audio::play takes it, "sound/engine/..."), picked at random
// (rnd) among the takes the pack has; "" = play the original sound. Runs: a worn engine (condition under
// 2.5) plays a rough start if its type has one. Won't catch: the type's own cranks plus the generic ones
// (weak battery, flooded). No starter: one of the clicks.
std::string engine_start_sound(const AssetPack& pack, const std::string& type, EngineStart r, float condition,
                               unsigned rnd);

}  // namespace gh
