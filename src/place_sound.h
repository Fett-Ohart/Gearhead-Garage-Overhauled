// Enhanced place sounds (N6, Fett's gap-check pick): a quiet background bed or two per place and rare short
// one-shots, in the original's sparse style (its car lot already has the field, crows and passing cars; the
// auction its crowd chatter). Files live only in the pack's hd/ folder (hd/sound/place/), so Original mode and a
// pack without them stay as they were.
#pragma once

#include <string>
#include <vector>

#include "assets.h"

namespace gh {

struct PlaceSounds {
    std::vector<std::string> beds;   // loops while the place is on screen ("sound/place/bed_*.wav")
    std::vector<std::string> shots;  // one of these now and then
    float gap_min = 0, gap_max = 0;  // seconds between shots
    bool quiet_crows = false;        // the lot at night: owls instead of the original's crows
    bool operator==(const PlaceSounds& o) const { return beds == o.beds && shots == o.shots; }
};

// What a screen sounds like now. wet: a rainy day (no snow on the ground); night: the lot's lamps are on;
// holiday: talk.h When::holiday() ("" if none, or holidays are off).
PlaceSounds place_sounds(const AssetPack& pack, const std::string& screen, bool updated, bool wet, bool night,
                         const std::string& holiday);

}  // namespace gh
