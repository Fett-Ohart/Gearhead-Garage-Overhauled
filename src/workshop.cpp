#include "workshop.h"

#include <algorithm>

namespace gh {

std::string Workshop::names(const Auto& car, const std::vector<int>& ids) {
    std::string out;
    std::vector<int> seen;
    for (int id : ids) {
        if (std::find(seen.begin(), seen.end(), id) != seen.end()) continue;
        seen.push_back(id);
        const PartDef* d = car.def().part(id);
        if (!out.empty()) out += ", ";
        out += d ? d->name : std::to_string(id);
    }
    return out;
}

bool Workshop::click_part(Auto& car, int part_id) {
    const PartDef* d = car.def().part(part_id);
    const FittedPart* f = car.find(part_id);
    if (!d || !f) return false;
    if (tab == 0) {
        status = d->name;
        return false;
    }
    if (int(d->region) != tab) {
        status = d->name;
        return false;
    }
    FitCheck c = car.can_remove(part_id);
    if (!c) {
        status = "Remove first: " + names(car, c.parts);
        return false;
    }
    FittedPart taken = *f;
    car.remove(part_id);
    bin.push_back(taken);
    status = "Removed " + d->name;
    return true;
}

bool Workshop::click_bin(Auto& car, int row) {
    int i = bin_scroll + row;
    if (row < 0 || i < 0 || i >= int(bin.size())) return false;
    const FittedPart p = bin[size_t(i)];
    const PartDef* d = car.def().part(p.id);
    if (!d) return false;
    FitCheck c = car.can_attach(p.id);
    if (!c) {
        if (c.code == FitCheck::needs_parts) status = "Fit first: " + names(car, c.parts);
        else if (c.code == FitCheck::conflict) status = "In the way: " + names(car, c.parts);
        else status = d->name + " is already on";
        return false;
    }
    car.attach(p.id, p.condition);
    bin.erase(bin.begin() + i);
    scroll(0);
    status = "Fitted " + d->name;
    return true;
}

void Workshop::scroll(int rows) {
    int max_scroll = std::max(0, int(bin.size()) - kBinRows);
    bin_scroll = std::clamp(bin_scroll + rows, 0, max_scroll);
}

std::string Workshop::bin_label(const Auto& car, int row) const {
    int i = bin_scroll + row;
    if (row < 0 || row >= kBinRows || i < 0 || i >= int(bin.size())) return {};
    const PartDef* d = car.def().part(bin[size_t(i)].id);
    return d ? d->name : "?";
}

}  // namespace gh
