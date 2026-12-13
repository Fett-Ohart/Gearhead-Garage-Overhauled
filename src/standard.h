// The standard parts check (Fett's rule: no vehicle goes in without every sensible stock part, upgrade and
// aftermarket part): a vehicle's parts against its type's list (kinds.h StandardKit), as tools/kitcheck.py.
#pragma once
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "kinds.h"

namespace gh {

class AssetPack;
struct CarDef;

struct StandardResult {
    std::vector<const StandardRow*> missing_stock, missing_upgrades;  // rows nothing matches (skipped ones left out)
    int upgrades = 0;      // distinct aftermarket parts (left/right/front/rear/back/inner/outer taken out of the names)
    int min_upgrades = 0;  // the type asks for at least this many
    bool ok() const { return missing_stock.empty() && missing_upgrades.empty() && upgrades >= min_upgrades; }
};
// parts: each part's name and whether it is aftermarket. skip: rows (by label) the vehicle doesn't need, with why.
StandardResult check_standard(const StandardKit& kit, const std::vector<std::pair<std::string, bool>>& parts,
                              const std::map<std::string, std::string>& skip = {});
// The vehicle's own skips: car.json "kit_skip" plus the pack's parts/kit_skip.json entry for its folder.
std::map<std::string, std::string> standard_skips(const AssetPack& pack, const CarDef& def, const std::string& folder);
// The check on a whole vehicle (its merged parts).
StandardResult check_vehicle_standard(const AssetPack& pack, const CarDef& def, const std::string& folder);
// One line for reports: "Missing standard parts: Radiator, Battery; upgrades 3 of 6." Empty when nothing is missing.
std::string standard_summary(const StandardResult& r);

}  // namespace gh
