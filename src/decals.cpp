#include "decals.h"

#include <algorithm>

namespace gh {

std::vector<DecalDef> load_decals(const AssetPack& pack) {
    std::vector<DecalDef> out;
    for (const auto& group : pack.list("decals")) {
        auto j = pack.load_json("decals/" + group + "/" + group + ".dpk.json");
        if (!j || !j->is_array()) continue;
        for (const auto& file : *j) {
            if (!file.is_object() || !file.contains("value") || !file["value"].is_array()) continue;
            for (const auto& rec : file["value"]) {
                if (rec.value("tag", -1) != 101 || !rec.contains("value") || !rec["value"].is_array()) continue;
                DecalDef d;
                for (const auto& f : rec["value"]) {
                    int t = f.value("tag", -1);
                    const auto& v = f["value"];
                    if (t == 1100 && v.is_number_integer()) d.id = v.get<int>();
                    else if (t == 1101 && v.is_string()) d.name = v.get<std::string>();
                    else if (t == 1102 && v.is_number()) d.price = v.get<float>();
                    else if (t == 1103 && v.is_number_integer()) d.recolor = v.get<int>() != 0;
                    else if (t == 1104 && v.is_number_integer()) d.copies = std::max(1, v.get<int>());
                    else if (t == 1105 && v.is_object() && v.contains("image")) d.image = "decals/" + group + "/" + v["image"].get<std::string>();
                    else if (t == 1106 && v.is_string()) d.unlock = v.get<std::string>();
                }
                d.added = group == "extra";
                if (d.id >= 0 && !d.image.empty()) out.push_back(d);
            }
        }
    }
    std::sort(out.begin(), out.end(), [](const DecalDef& a, const DecalDef& b) { return a.id < b.id; });
    return out;
}

const DecalDef* find_decal(const std::vector<DecalDef>& all, int id) {
    for (const auto& d : all) if (d.id == id) return &d;
    return nullptr;
}

std::vector<DecalDef> decals_on_sale(const std::vector<DecalDef>& all, const std::vector<std::string>& unlocks, bool enhanced) {
    std::vector<DecalDef> out;
    for (const auto& d : all) {
        if (d.added && !enhanced) continue;
        if (!d.unlock.empty() && std::find(unlocks.begin(), unlocks.end(), d.unlock) == unlocks.end()) continue;
        out.push_back(d);
    }
    return out;
}

void add_decals(std::vector<OwnedDecal>& have, int id, int copies) {
    for (auto& d : have) if (d.id == id) { d.copies += copies; return; }
    have.push_back({id, copies});
}

bool use_decal(std::vector<OwnedDecal>& have, int id) {
    for (size_t i = 0; i < have.size(); ++i)
        if (have[i].id == id && have[i].copies > 0) {
            if (--have[i].copies == 0) have.erase(have.begin() + long(i));
            return true;
        }
    return false;
}

}  // namespace gh
