#include "decals.h"

#include <algorithm>

namespace gh {

namespace {

// Where the original game's stickers go in the Enhanced catalog.
std::string original_section(const std::string& group, const DecalDef& d) {
    if (group == "flags" || group == "shapes") return "flags";
    if (group == "numbers") return "numbers";
    const std::string& n = d.name;
    auto has = [&](const char* w) { return n.find(w) != std::string::npos; };
    if (has("Flame") || has("Fire") || has("Burn") || has("Flamish") || has("Flamelets")) {
        if (n != "Fireskull") return "flames";
    }
    if (has("Skull") || has("Fireskull") || has("Reaper") || has("Eagle") || has("Cobra") || has("Banshee") || has("Scorpion") ||
        has("Cow girl") || has("Spider") || has("Smiley") || has("Phoenix"))
        return "animals";
    return "symbols";
}

}  // namespace

const std::vector<DecalSection>& decal_sections() {
    static const std::vector<DecalSection> list = {
        {"animals", "Animals"}, {"symbols", "Symbols"}, {"letters", "Letters"}, {"numbers", "Numbers"}, {"stripes", "Stripes"},
        {"flames", "Flames"}, {"flags", "Flags"}, {"holiday", "Holiday"}, {"farm", "Farm"}, {"offroad", "Off-road"}, {"rigs", "Rigs"}, {"bikes", "Bike"},
        {"unlocked", "Unlocked"}};
    return list;
}

int decal_section_index(const std::string& key) {
    const auto& l = decal_sections();
    for (size_t i = 0; i < l.size(); ++i) if (key == l[i].key) return int(i);
    return int(l.size()) - 1;
}

std::vector<int> section_starts(const std::vector<DecalDef>& sale) {
    std::vector<int> out(decal_sections().size(), -1);
    for (size_t i = 0; i < sale.size(); ++i) {
        int s = decal_section_index(sale[i].section);
        if (out[size_t(s)] < 0) out[size_t(s)] = int(i);
    }
    return out;
}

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
                    else if (t == 1107 && v.is_string()) d.section = v.get<std::string>();
                }
                d.added = group == "extra";
                if (d.section.empty()) d.section = original_section(group, d);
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
    if (enhanced)
        std::stable_sort(out.begin(), out.end(), [](const DecalDef& a, const DecalDef& b) {
            int sa = decal_section_index(a.section), sb = decal_section_index(b.section);
            return sa != sb ? sa < sb : a.id < b.id;
        });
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
