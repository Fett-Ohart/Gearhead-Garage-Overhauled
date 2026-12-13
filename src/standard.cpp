#include "standard.h"

#include <algorithm>
#include <cctype>
#include <regex>
#include <set>
#include <sstream>

#include "assets.h"
#include "cardef.h"

namespace gh {

namespace {
bool row_matches(const StandardRow& r, const std::string& name) {
    try {
        return std::regex_search(name, std::regex(r.regex, std::regex::icase | std::regex::ECMAScript));
    } catch (const std::regex_error&) {
        std::string a = name, b = r.regex;  // a bad pattern: a plain word match
        for (auto& c : a) c = char(std::tolower(static_cast<unsigned char>(c)));
        for (auto& c : b) c = char(std::tolower(static_cast<unsigned char>(c)));
        return !b.empty() && a.find(b) != std::string::npos;
    }
}
std::string sideless(const std::string& name) {
    static const std::set<std::string> kSide = {"left", "right", "front", "rear", "back", "inner", "outer"};
    std::istringstream in(name);
    std::string w, out;
    while (in >> w) {
        std::string l = w;
        for (auto& c : l) c = char(std::tolower(static_cast<unsigned char>(c)));
        if (kSide.count(l)) continue;
        out += (out.empty() ? "" : " ") + l;
    }
    return out;
}
}  // namespace

StandardResult check_standard(const StandardKit& kit, const std::vector<std::pair<std::string, bool>>& parts,
                              const std::map<std::string, std::string>& skip) {
    StandardResult r;
    r.min_upgrades = kit.min_upgrades;
    auto have = [&](const StandardRow& row, bool custom) {
        for (const auto& [name, c] : parts)
            if (c == custom && row_matches(row, name)) return true;
        return false;
    };
    for (const auto& row : kit.stock)
        if (!skip.count(row.label) && !have(row, false)) r.missing_stock.push_back(&row);
    for (const auto& row : kit.upgrades)
        if (!skip.count(row.label) && !have(row, true)) r.missing_upgrades.push_back(&row);
    std::set<std::string> ups;
    for (const auto& [name, c] : parts)
        if (c) ups.insert(sideless(name));
    r.upgrades = int(ups.size());
    return r;
}

std::map<std::string, std::string> standard_skips(const AssetPack& pack, const CarDef& def, const std::string& folder) {
    std::map<std::string, std::string> out = def.kit_skip;
    for (const char* path : {"parts/kit_skip.json", "data/parts/kit_skip.json"})
        if (pack.exists(path))
            if (auto j = pack.load_json(path); j && j->is_object())
                if (auto it = j->find(folder); it != j->end() && it->is_object())
                    for (const auto& [k, v] : it->items()) out[k] = v.is_string() ? v.get<std::string>() : std::string("not needed");
    return out;
}

StandardResult check_vehicle_standard(const AssetPack& pack, const CarDef& def, const std::string& folder) {
    std::vector<std::pair<std::string, bool>> parts;
    for (const auto& p : def.parts) parts.push_back({p.name, p.custom});
    return check_standard(kind_profile(def).standard, parts, standard_skips(pack, def, folder));
}

std::string standard_summary(const StandardResult& r) {
    if (r.ok()) return {};
    std::string out;
    auto list = [&](const std::vector<const StandardRow*>& v, const char* head) {
        if (v.empty()) return;
        out += (out.empty() ? "" : " ") + std::string(head);
        for (size_t i = 0; i < v.size(); ++i) out += (i ? ", " : " ") + v[i]->label;
        out += ".";
    };
    list(r.missing_stock, "Missing standard parts:");
    list(r.missing_upgrades, "Missing upgrades:");
    if (r.upgrades < r.min_upgrades)
        out += (out.empty() ? "" : " ") + std::string("Upgrades: ") + std::to_string(r.upgrades) + " of " + std::to_string(r.min_upgrades) + ".";
    return out;
}

}  // namespace gh
