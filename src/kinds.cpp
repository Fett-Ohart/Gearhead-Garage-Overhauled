#include "kinds.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>

#include "engine_sound.h"

namespace gh {

namespace {

std::vector<KindProfile> builtin() {
    KindProfile car;  // the values the game always used
    KindProfile bike;
    bike.id = "bike";
    bike.label = "Bike";
    bike.noun = "bike";
    bike.base = VehicleKind::bike;
    bike.lean = 0.14f;  // about 8 degrees onto the kickstand
    bike.labor = {1.9f, 1.9f, 1.9f, 2.0f, 2.8f};
    bike.share = 0.25f;
    bike.id_first = 500;
    bike.id_last = 599;
    bike.parts = {35, 55};
    bike.bolts = {100, 190};
    bike.tires = "bike";
    bike.prices = "bike";
    bike.size = SizeClass::small;
    bike.length = 140;
    bike.tri_budget = 30000;
    bike.starters = {{"Minibike", "minibike.model.json"}};  // after the built-in bike starters (bike.json says the same)
    car.id_first = 0;
    car.id_last = 499;
    car.interior = true;   // Enhanced INTERIOR tab (dash, carpet, seats...): the Model Creator Inside toggle
    car.sets = {{"2000s", 0.6f, kFirstNewCarId, kLastNewCarId}};  // the 2002-2010 cars: 6 car picks in 10, the originals 4
    return {car, bike};
}

std::vector<KindProfile>& profiles() {
    static std::vector<KindProfile> v = builtin();
    return v;
}

}  // namespace

std::string kind_tab_picture(const std::string& slot, const std::string& word, bool down) {
    std::string w = word;
    for (char& c : w) c = c == ' ' ? '_' : char(std::tolower(static_cast<unsigned char>(c)));
    return "gfx/Gfx24/tabs/" + slot + "_" + w + (down ? "_dn.png" : "_up.png");
}

SizeClass size_class_from(const std::string& s) {
    if (s == "small") return SizeClass::small;
    if (s == "large") return SizeClass::large;
    if (s == "xlarge" || s == "extra large") return SizeClass::xlarge;
    return SizeClass::normal;
}

const char* size_class_name(SizeClass s) {
    switch (s) {
        case SizeClass::small: return "small";
        case SizeClass::large: return "large";
        case SizeClass::xlarge: return "xlarge";
        default: return "normal";
    }
}

float size_class_scale(SizeClass s) {
    static const float f[4] = {0.6f, 1.0f, 1.6f, 2.6f};
    return f[std::clamp(int(s), 0, 3)];
}

bool kind_profile_from_json(const nlohmann::json& j, KindProfile& out, std::string& error) {
    if (!j.is_object()) { error = "not an object"; return false; }
    KindProfile k;
    k.id = j.value("id", std::string());
    if (k.id.empty()) { error = "no id"; return false; }
    for (char c : k.id)
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_')) { error = "id must be letters, digits or _"; return false; }
    k.label = j.value("label", k.id);
    k.noun = j.value("noun", k.id);
    k.base = j.value("base", std::string("car")) == "bike" ? VehicleKind::bike : VehicleKind::car;
    k.lean = j.value("lean", 0.0f);
    if (auto it = j.contains("labor") ? j.find("labor") : j.find("labour"); it != j.end() && it->is_array())  // "labour": before the American spelling
        for (size_t i = 0; i < 5 && i < it->size(); ++i)
            if ((*it)[i].is_number()) k.labor[i] = (*it)[i].get<float>();
    k.share = std::clamp(j.value("share", 0.0f), 0.0f, 1.0f);
    k.share_by_month.clear();
    if (j.contains("share_by_month") && j["share_by_month"].is_array() && j["share_by_month"].size() == 12)
        for (const auto& e : j["share_by_month"]) k.share_by_month.push_back(e.is_number() ? std::clamp(e.get<float>(), 0.0f, 1.0f) : k.share);
    k.id_first = j.value("id_first", -1);
    k.id_last = j.value("id_last", -1);
    auto pair = [&](const char* key, std::array<int, 2>& v) {
        if (auto it = j.find(key); it != j.end() && it->is_array() && it->size() == 2 && (*it)[0].is_number_integer() &&
                                   (*it)[1].is_number_integer())
            v = {(*it)[0].get<int>(), (*it)[1].get<int>()};
    };
    pair("parts", k.parts);
    pair("bolts", k.bolts);
    k.tires = j.value("tires", j.value("tyres", k.id));  // "tyres": before the American spelling
    k.prices = j.value("prices", std::string("car")) == "bike" ? "bike" : "car";
    k.size = size_class_from(j.value("size", std::string("normal")));
    k.length = std::max(20.0f, j.value("length", 315.0f));
    if (auto it = j.find("engines"); it != j.end() && it->is_array())
        for (const auto& e : *it)
            if (e.is_string()) k.engines.push_back(e.get<std::string>());
    k.starter = j.value("starter", std::string());
    if (auto it = j.find("starters"); it != j.end() && it->is_array())
        for (const auto& e : *it)
            if (e.is_object() && e.contains("label") && e.contains("file") && e["label"].is_string() && e["file"].is_string())
                k.starters.emplace_back(e["label"].get<std::string>(), e["file"].get<std::string>());
    k.engine = j.value("engine", true);
    k.hitch = j.value("hitch", false);
    k.interior = j.value("interior", false);
    if (j.contains("tri_budget") && j["tri_budget"].is_number_integer()) k.tri_budget = std::max(1000, j["tri_budget"].get<int>());
    if (j.contains("tabs") && j["tabs"].is_object()) {
        static const char* keys[3] = {"engine", "body", "gear"};
        for (int i = 0; i < 3; ++i)
            if (j["tabs"].contains(keys[i]) && j["tabs"][keys[i]].is_string()) k.tabs[size_t(i)] = j["tabs"][keys[i]].get<std::string>();
    }
    if (auto it = j.find("decal_spots"); it != j.end() && it->is_array())
        for (const auto& e : *it)
            if (e.is_string()) k.decal_spots.push_back(e.get<std::string>());
    if (auto it = j.find("standard"); it != j.end() && it->is_object()) {
        k.standard.min_upgrades = std::max(0, it->value("min_upgrades", 0));
        auto rows = [](const nlohmann::json& a, std::vector<StandardRow>& out) {
            if (!a.is_array()) return;
            for (const auto& r : a)
                if (r.is_array() && r.size() >= 2 && r[0].is_string() && r[1].is_string())
                    out.push_back({r[0].get<std::string>(), r[1].get<std::string>(),
                                   r.size() > 2 && r[2].is_string() ? r[2].get<std::string>() : std::string()});
        };
        if (it->contains("stock")) rows((*it)["stock"], k.standard.stock);
        if (it->contains("upgrades")) rows((*it)["upgrades"], k.standard.upgrades);
    }
    if (auto it = j.find("sets"); it != j.end() && it->is_array())
        for (const auto& e : *it) {
            if (!e.is_object() || !e.contains("id") || !e["id"].is_string()) continue;
            KindSet ks;
            ks.id = e["id"].get<std::string>();
            ks.share = std::clamp(e.value("share", 0.0f), 0.0f, 1.0f);
            ks.id_first = e.value("id_first", -1);
            ks.id_last = e.value("id_last", -1);
            k.sets.push_back(std::move(ks));
        }
    out = std::move(k);
    return true;
}

nlohmann::json kind_profile_to_json(const KindProfile& k) {
    nlohmann::json j;
    j["id"] = k.id;
    j["label"] = k.label;
    j["noun"] = k.noun;
    j["base"] = k.base == VehicleKind::bike ? "bike" : "car";
    j["lean"] = k.lean;
    j["labor"] = k.labor;
    j["share"] = k.share;
    if (k.share_by_month.size() == 12) j["share_by_month"] = k.share_by_month;
    j["id_first"] = k.id_first;
    j["id_last"] = k.id_last;
    j["parts"] = k.parts;
    j["bolts"] = k.bolts;
    j["tires"] = k.tires;
    j["prices"] = k.prices;
    j["size"] = size_class_name(k.size);
    j["length"] = k.length;
    j["engines"] = k.engines;
    if (!k.starter.empty()) j["starter"] = k.starter;
    if (!k.starters.empty()) {
        j["starters"] = nlohmann::json::array();
        for (const auto& [label, file] : k.starters) j["starters"].push_back({{"label", label}, {"file", file}});
    }
    j["engine"] = k.engine;
    j["hitch"] = k.hitch;
    if (k.interior) j["interior"] = true;
    j["tri_budget"] = k.tri_budget;
    if (!k.tabs[0].empty() || !k.tabs[1].empty() || !k.tabs[2].empty()) {
        static const char* keys[3] = {"engine", "body", "gear"};
        auto& t = j["tabs"] = nlohmann::json::object();
        for (int i = 0; i < 3; ++i)
            if (!k.tabs[size_t(i)].empty()) t[keys[i]] = k.tabs[size_t(i)];
    }
    j["decal_spots"] = k.decal_spots;
    if (!k.standard.empty()) {
        auto rows = [](const std::vector<StandardRow>& v) {
            nlohmann::json a = nlohmann::json::array();
            for (const auto& r : v) {
                nlohmann::json e = {r.label, r.regex};
                if (!r.lib.empty()) e.push_back(r.lib);
                a.push_back(e);
            }
            return a;
        };
        j["standard"] = {{"min_upgrades", k.standard.min_upgrades}, {"stock", rows(k.standard.stock)}, {"upgrades", rows(k.standard.upgrades)}};
    }
    if (!k.sets.empty()) {
        j["sets"] = nlohmann::json::array();
        for (const auto& ks : k.sets)
            j["sets"].push_back({{"id", ks.id}, {"share", ks.share}, {"id_first", ks.id_first}, {"id_last", ks.id_last}});
    }
    return j;
}

void reset_kind_profiles() { profiles() = builtin(); }

void set_kind_profile_for_tests(const KindProfile& k) {
    for (auto& p : profiles())
        if (p.id == k.id) { p = k; return; }
    profiles().push_back(k);
}

void load_kind_profiles(const AssetPack& pack) {
    reset_kind_profiles();
    auto index = pack.load_json("kinds/index.json");  // ["atv", ...]: build_assets writes it from data/kinds
    if (!index || !index->is_array()) return;
    for (const auto& e : *index) {
        if (!e.is_string()) continue;
        auto j = pack.load_json("kinds/" + e.get<std::string>() + ".json");
        KindProfile k;
        std::string error;
        if (!j || !kind_profile_from_json(*j, k, error)) continue;
        auto& v = profiles();
        auto it = std::find_if(v.begin(), v.end(), [&](const KindProfile& p) { return p.id == k.id; });
        if (it != v.end()) {
            if (!j->contains("sets")) k.sets = it->sets;  // a pack from before sets: the built-in ones (the 2000s cars)
            *it = std::move(k);
        } else {
            v.push_back(std::move(k));
        }
    }
}

const std::vector<KindProfile>& kind_profiles() { return profiles(); }

const KindProfile& kind_profile(const std::string& id) {
    const auto& v = profiles();
    for (const auto& k : v)
        if (k.id == id) return k;
    return v.front();  // car
}

std::string with_noun(std::string text, const KindProfile& k) {
    if (k.noun == "car") return text;
    for (const char* from : {"the whole car", "your car", "the car", "this car", "my car"}) {
        std::string f = from;
        std::string to = f.substr(0, f.size() - 3) + k.noun;
        for (size_t at = 0; (at = text.find(f, at)) != std::string::npos;) {
            // whole words only ("the cart" stays)
            const size_t end = at + f.size();
            if (end < text.size() && std::isalpha(static_cast<unsigned char>(text[end]))) { at = end; continue; }
            text.replace(at, f.size(), to);
            at += to.size();
        }
    }
    return text;
}

const std::vector<EngineType>& engine_list(const AssetPack* pack) {
    static std::vector<EngineType> list;
    static bool from_pack = false;
    if (list.empty() || (pack && !from_pack)) {
        list.clear();
        if (pack) {
            if (auto j = pack->load_json("sound/engines.json"); j && j->is_array()) {
                for (const auto& e : *j)
                    if (e.is_object() && e.contains("id") && e["id"].is_string())
                        list.push_back({e["id"].get<std::string>(), e.value("label", e["id"].get<std::string>())});
                from_pack = !list.empty();
            }
        }
        if (list.empty())
            for (const auto& t : engine_types()) list.push_back({t, engine_type_name(t)});
    }
    return list;
}

bool decal_spot_ok(const CarDef& def, const std::string& node) {
    if (!def.decal_spots.empty()) return std::find(def.decal_spots.begin(), def.decal_spots.end(), node) != def.decal_spots.end();
    const auto& words = kind_profile(def).decal_spots;
    if (words.empty()) return true;
    std::string n = node;
    for (auto& c : n) c = char(std::tolower(static_cast<unsigned char>(c)));
    for (std::string w : words) {
        for (auto& c : w) c = char(std::tolower(static_cast<unsigned char>(c)));
        if (!w.empty() && n.find(w) != std::string::npos) return true;
    }
    return false;
}

bool kinds_match(const std::vector<std::string>& fits, const std::string& kind) {
    if (fits.empty()) return true;
    const std::string k = kind.empty() ? "car" : kind;
    return std::find(fits.begin(), fits.end(), k) != fits.end();
}

}  // namespace gh
