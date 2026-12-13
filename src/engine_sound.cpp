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
    {"twostroke", "Two-stroke"}, {"ptwin", "Parallel twin (bike)"},
};
// The official cars (their car.json stays as it was).
const std::map<std::string, std::string> kOfficial = {
    {"Mustang", "v8_classic"}, {"tbird", "v8_classic"}, {"torino", "v8_classic"}, {"cammod", "v8_classic"},
    {"f150", "v8_oldtruck"},   {"bronco", "v8_oldtruck"}, {"ecoline", "v8_oldtruck"},
    {"cab", "six_oldcar"},     {"fairmont", "six_oldcar"}, {"escort", "four_small"},
    {"F350", "diesel"},        {"dbuggy", "flat4_vw"},    {"Indycar", "race"},  {"santa", "sleigh"},
};
}  // namespace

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

std::string engine_start_sound(const AssetPack& pack, const std::string& type, EngineStart r, float condition,
                               unsigned rnd) {
    std::vector<std::string> pick;
    if (r == EngineStart::no_starter) {
        if (!type.empty()) pick = sound_takes(pack, "engine", type + "_click");
        if (pick.empty()) pick = sound_takes(pack, "engine", "any_click");
    } else if (r == EngineStart::false_start) {
        if (!type.empty()) pick = sound_takes(pack, "engine", type + "_false");
        auto any = sound_takes(pack, "engine", "any_false");
        if (type != "sleigh") pick.insert(pick.end(), any.begin(), any.end());
    } else if (!type.empty()) {
        if (condition < 2.5f) pick = sound_takes(pack, "engine", type + "_rough");
        if (pick.empty()) pick = sound_takes(pack, "engine", type + "_start");
    }
    return pick.empty() ? std::string() : pick[rnd % pick.size()];
}

}  // namespace gh
