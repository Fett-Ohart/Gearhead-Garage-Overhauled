#include "engine_sound.h"

#include <algorithm>
#include <map>

namespace gh {

namespace {
struct TypeInfo { const char* type; const char* name; };
// Cars, then bikes (the bikes' sounds come from the motorcycle work; a type with no files plays the originals).
const TypeInfo kTypes[] = {
    {"v8_classic", "Classic V8"},     {"v8_oldtruck", "Old truck V8"}, {"six_oldcar", "Old six"},
    {"four_small", "Small four"},     {"diesel", "Diesel"},            {"flat4_vw", "Air-cooled flat four"},
    {"race", "Race engine"},          {"v8_modern", "Modern V8"},      {"v6_modern", "Modern V6"},
    {"four_modern", "Modern four"},   {"diesel_modern", "Modern diesel"}, {"hybrid", "Hybrid"},
    {"sleigh", "Sleigh bells"},       {"vtwin", "V-twin"},             {"inline4", "Inline four (bike)"},
    {"twostroke", "Two-stroke"}, {"ptwin", "Parallel twin (bike)"}, {"scooter", "Scooter"},
    // Farm tractors: an old two-cylinder pop, a hand-cranked starter, a diesel brought to life by its pony motor.
    {"tractor_twin", "Two-cylinder tractor"}, {"tractor_crank", "Hand-crank tractor"}, {"tractor_pony", "Pony-start diesel"},
};
// The official cars (their car.json stays as it was).
const std::map<std::string, std::string> kOfficial = {
    {"Mustang", "v8_classic"}, {"tbird", "v8_classic"}, {"torino", "v8_classic"}, {"cammod", "v8_classic"},
    {"f150", "v8_oldtruck"},   {"bronco", "v8_oldtruck"}, {"ecoline", "v8_oldtruck"},
    {"cab", "six_oldcar"},     {"fairmont", "six_oldcar"}, {"escort", "four_small"},
    {"F350", "diesel"},        {"dbuggy", "flat4_vw"},    {"Indycar", "race"},  {"santa", "sleigh"},
};
const std::map<std::string, std::string> kGroup = {
    {"four_small", "small"},  {"four_modern", "small"}, {"hybrid", "small"},
    {"six_oldcar", "family"}, {"v6_modern", "family"},
    {"v8_classic", "v8"},     {"v8_modern", "v8"},
    {"v8_oldtruck", "truck"}, {"diesel", "diesel"},     {"diesel_modern", "diesel"},
    {"flat4_vw", "buggy"},    {"race", "race"},
};
bool big(const std::string& group) {
    return group == "v8" || group == "truck" || group == "diesel" || group == "tractor_twin" || group == "tractor_pony";
}
// Bikes have their own no-starts (Fett's picks); the cars' clunk-and-crank takes are not mixed in.
bool bike(const std::string& group) {
    return group == "vtwin" || group == "inline4" || group == "twostroke" || group == "ptwin" || group == "scooter";
}
}  // namespace

std::string engine_group(const std::string& type) {
    auto it = kGroup.find(type);
    return it == kGroup.end() ? type : it->second;
}

float engine_start_pitch(float condition, unsigned rnd) {
    float u = float(rnd % 1001) / 1000.0f;  // 0..1
    return condition < 2.5f ? 0.93f + 0.05f * u : 0.97f + 0.07f * u;
}

std::string engine_type(const CarDef& def) {
    if (!def.engine.empty()) return def.engine;
    auto it = kOfficial.find(def.folder);
    return it == kOfficial.end() ? std::string() : it->second;
}

const std::vector<std::string>& engine_types() {
    static const std::vector<std::string> list = [] {
        std::vector<std::string> v;
        for (const auto& t : kTypes) v.push_back(t.type);
        return v;
    }();
    return list;
}

std::string engine_type_name(const std::string& type) {
    for (const auto& t : kTypes)
        if (type == t.type) return t.name;
    return type;
}

float engine_condition(const Auto& car) {
    int sum = 0, n = 0;
    for (const auto& f : car.fitted()) {
        const PartDef* d = car.def().part(f.id);
        if (d && d->region == Region::engine) { sum += f.condition; ++n; }
    }
    return n ? float(sum) / float(n) : 3.0f;
}

std::string engine_start_sound(const AssetPack& pack, const std::string& engine, EngineStart r, float condition,
                               unsigned rnd) {
    const std::string type = engine_group(engine);
    std::vector<std::string> pick;
    if (r == EngineStart::no_starter) {
        if (!type.empty()) pick = sound_takes(pack, "engine", type + "_click");
        if (pick.empty()) pick = sound_takes(pack, "engine", "any_click");
    } else if (r == EngineStart::false_start) {
        if (!type.empty()) pick = sound_takes(pack, "engine", type + "_false");
        if (big(type)) {
            auto deep = sound_takes(pack, "engine", "big_false");
            pick.insert(pick.end(), deep.begin(), deep.end());
        }
        auto any = sound_takes(pack, "engine", "any_false");
        if (type != "sleigh" && !(bike(type) && !pick.empty())) pick.insert(pick.end(), any.begin(), any.end());
    } else if (!type.empty()) {
        if (condition < 2.5f) pick = sound_takes(pack, "engine", type + "_rough");
        if (pick.empty()) pick = sound_takes(pack, "engine", type + "_start");
    }
    return pick.empty() ? std::string() : pick[rnd % pick.size()];
}

std::string engine_dyno_sound(const AssetPack& pack, const std::string& engine, unsigned rnd) {
    const std::string type = engine_group(engine);
    if (type.empty()) return {};
    auto pick = sound_takes(pack, "engine", type + "_dyno");
    return pick.empty() ? std::string() : pick[rnd % pick.size()];
}

}  // namespace gh
