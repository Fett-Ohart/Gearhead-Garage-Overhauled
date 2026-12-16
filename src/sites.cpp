#include "sites.h"

#include <algorithm>

namespace gh::sites {

std::vector<Site> list(const Mechanic& m) {
    std::vector<Site> out;
    if (!m.crew.is_object() || !m.crew.contains("sites") || !m.crew["sites"].is_array()) return out;
    for (const auto& j : m.crew["sites"]) {
        if (!j.is_object()) continue;
        Site s;
        s.id = j.value("id", ""); s.name = j.value("name", ""); s.kind = j.value("kind", "");
        s.opened_day = j.value("opened_day", 0); s.of = j.value("of", "");
        if (!s.id.empty()) out.push_back(s);
    }
    return out;
}

int count_kind(const Mechanic& m, const std::string& kind) {
    const auto all = list(m);
    return int(std::count_if(all.begin(), all.end(), [&](const Site& s) { return s.kind == kind; }));
}
bool has_kind(const Mechanic& m, const std::string& kind) { return count_kind(m, kind) > 0; }

void add(Mechanic& m, const Site& s) {
    if (!m.crew.is_object()) m.crew = nlohmann::json::object();
    auto& a = m.crew["sites"];
    if (!a.is_array()) a = nlohmann::json::array();
    a.push_back({{"id", s.id}, {"name", s.name}, {"kind", s.kind}, {"opened_day", s.opened_day}, {"of", s.of}});
}

std::vector<Site> stores_without_yard(const Mechanic& m) {
    const auto all = list(m);
    std::vector<Site> out;
    for (const auto& s : all)
        if (s.kind == "shop" && std::none_of(all.begin(), all.end(), [&](const Site& y) { return y.kind == "yard" && y.of == s.id; }))
            out.push_back(s);
    return out;
}

bool build_store_yard(Mechanic& m, int day) {
    const auto free = stores_without_yard(m);
    if (free.empty() || m.skill < kStoreYardRank || m.cash < float(kStoreYardPrice)) return false;
    m.cash -= float(kStoreYardPrice);
    add(m, {"yard_" + free[0].id, free[0].name + " Yard", "yard", day, free[0].id});
    return true;
}

}  // namespace gh::sites
