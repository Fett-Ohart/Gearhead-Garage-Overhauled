#include "place_sound.h"

#include "audio.h"

namespace gh {

namespace {
void add_bed(const AssetPack& pack, PlaceSounds& p, const std::string& name) {
    const std::string rel = "sound/place/" + name + ".wav";
    if (pack.exists("hd/" + rel)) p.beds.push_back(rel);
}
void add_shots(const AssetPack& pack, PlaceSounds& p, const std::string& stem) {
    auto t = sound_takes(pack, "place", stem);
    p.shots.insert(p.shots.end(), t.begin(), t.end());
}
}  // namespace

PlaceSounds place_sounds(const AssetPack& pack, const std::string& screen, bool updated, bool wet, bool night,
                         const std::string& holiday) {
    PlaceSounds p;
    if (!updated) return p;
    const bool outdoor = screen == "carlot" || screen == "junkyard" || screen == "truckyard";
    if (screen == "workshop") {
        if (wet) add_bed(pack, p, "bed_workshop_rain");  // rain on the roof; the shop's far-off life stays as it is
        return p;
    }
    if (screen == "carlot") {
        if (night) add_bed(pack, p, "bed_lot_night");
        if (night) add_shots(pack, p, "lotnight");
        p.quiet_crows = night;
    } else if (screen == "junkyard") {
        add_bed(pack, p, "bed_junkyard");
        add_shots(pack, p, "junkyard");
    } else if (screen == "truckyard") {
        add_bed(pack, p, "bed_truckyard");
        add_bed(pack, p, "bed_truckyard_road");
        add_shots(pack, p, "truckyard");
    } else if (screen == "auction") {
        add_shots(pack, p, "auction");  // a cough or a chair under the crowd's chatter
    } else {
        return p;
    }
    if (outdoor) {
        if (wet) add_bed(pack, p, "bed_lot_rain");
        if (holiday == "christmas") add_shots(pack, p, "holiday_christmas");
        if ((holiday == "july4" || holiday == "newyear") && night) add_shots(pack, p, "holiday_fireworks");
    }
    p.gap_min = screen == "auction" ? 20.0f : screen == "junkyard" ? 15.0f : 25.0f;
    p.gap_max = screen == "auction" ? 50.0f : screen == "junkyard" ? 45.0f : 60.0f;
    return p;
}

}  // namespace gh
