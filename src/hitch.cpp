#include "hitch.h"

#include <algorithm>

#include "autoparts.h"
#include "mechanic.h"

namespace gh {

namespace {

// Small campers an RV can pull (short and light): the rest want a pickup or SUV.
bool small_camper(const std::string& folder) {
    static const char* small[] = {"teardrop_1947", "serro_scotty", "scamp_13", "forest_river_rpod", "offroad_teardrop",
                                  "coleman_popup", "aframe_camper", "shasta_airflyte", "apache_eagle", "hilo_trailer"};
    return std::any_of(std::begin(small), std::end(small), [&](const char* s) { return folder == s; });
}

bool pickup_or_suv(const CarDef& d, bool pickup_only, const AssetPack* pack) {
    if (d.kind_id != "car" && d.kind_id != "offroad") return false;
    const std::string label = stance_class_label(d, pack);
    const bool truck = label == "Truck" || d.cls == "work" ||
                       std::find(d.tags.begin(), d.tags.end(), "truck") != d.tags.end() ||
                       std::find(d.tags.begin(), d.tags.end(), "pickup") != d.tags.end();
    if (pickup_only) return truck;
    return truck || label == "Off-Road";
}

}  // namespace

bool is_yard_vehicle(const std::string& kind_id) { return kind_id == "rig" || kind_id == "semi_trailer"; }

namespace {
std::vector<int>& yard_ids() { static std::vector<int> ids; return ids; }
}  // namespace

void set_yard_car_ids(const std::vector<int>& ids) {
    yard_ids() = ids;
    std::sort(yard_ids().begin(), yard_ids().end());
}
bool is_yard_car_id(int car_id) { return std::binary_search(yard_ids().begin(), yard_ids().end(), car_id); }

bool is_towable(const CarDef& t) {
    if (t.kind_id == "semi_trailer") return true;
    if (t.kind_id == "camper") return t.folder != "truck_camper";
    return t.kind_id == "trailer";
}

bool can_pull(const CarDef& d, const AssetPack* pack) {
    return d.kind_id == "rig" || d.kind_id == "rv" || pickup_or_suv(d, false, pack);
}

HitchCheck can_tow(const CarDef& tow, const CarDef& t, const AssetPack* pack) {
    if (!is_towable(t)) return {false, t.folder == "truck_camper" ? "Rides in a pickup bed, not on a hitch" : "Not a trailer"};
    if (t.kind_id == "semi_trailer") {
        if (tow.kind_id == "rig") return {true, "Fits: any semi tractor"};
        return {false, "Needs a semi tractor's fifth wheel"};
    }
    if (tow.kind_id == "rig") return {false, "A semi tractor has no ball hitch"};
    if (t.folder == "fifth_wheel") {
        if (pickup_or_suv(tow, true, pack)) return {true, "Fits: pickups"};
        return {false, "A fifth wheel needs a pickup"};
    }
    if (tow.kind_id == "rv") {
        if (small_camper(t.folder)) return {true, "Fits: pickups, SUVs and RVs"};
        return {false, "Too big for an RV to tow"};
    }
    if (pickup_or_suv(tow, false, pack)) return {true, small_camper(t.folder) ? "Fits: pickups, SUVs and RVs" : "Fits: pickups and SUVs"};
    return {false, "Needs a pickup or SUV"};
}

std::string fits_line(const CarDef& t) {
    if (!is_towable(t)) return "";
    if (t.kind_id == "semi_trailer") return "Fits: any semi tractor";
    if (t.folder == "fifth_wheel") return "Fits: pickups";
    return small_camper(t.folder) ? "Fits: pickups, SUVs and RVs" : "Fits: pickups and SUVs";
}

OwnedCar* towed_behind(Mechanic& m, const OwnedCar& tow) {
    if (tow.job_car || tow.in_workshop || tow.parked_bay >= 0 || tow.career_num <= 0) return nullptr;
    for (auto& c : m.cars)
        if (&c != &tow && !c.job_car && !c.in_workshop && c.parked_bay < 0 && c.towed_by == tow.career_num) return &c;
    return nullptr;
}

OwnedCar* towing(Mechanic& m, const OwnedCar& t) {
    if (t.towed_by <= 0 || t.job_car || t.in_workshop || t.parked_bay >= 0) return nullptr;
    for (auto& c : m.cars)
        if (&c != &t && !c.job_car && !c.in_workshop && c.parked_bay < 0 && c.career_num == t.towed_by) return &c;
    return nullptr;
}

bool hitch(Mechanic& m, OwnedCar& tow, OwnedCar& t) {
    if (&tow == &t || tow.job_car || t.job_car || tow.in_workshop || t.in_workshop || tow.parked_bay >= 0 || t.parked_bay >= 0 ||
        tow.career_num <= 0)
        return false;
    unhitch(m, tow);
    unhitch(m, t);
    t.towed_by = tow.career_num;
    return true;
}

void unhitch(Mechanic& m, OwnedCar& c) {
    c.towed_by = 0;
    for (auto& o : m.cars)
        if (o.towed_by == c.career_num && c.career_num > 0) o.towed_by = 0;
}

}  // namespace gh
