#include "catalog.h"

#include <cctype>

#include <algorithm>

namespace gh {

std::vector<const PartDef*> Catalog::entries(const CarDef& car) const {
    std::vector<const PartDef*> out;
    if (tab < 1 || tab > 3) return out;
    auto lower = [](std::string t) {
        for (char& c : t) c = char(std::tolower(static_cast<unsigned char>(c)));
        return t;
    };
    const std::string f = lower(find);
    for (const auto& p : car.parts)
        if (!p.name.empty() && (f.empty() ? int(p.region) == tab : lower(p.name).find(f) != std::string::npos)) out.push_back(&p);
    return out;
}

int Catalog::spreads(const CarDef& car) const {
    int n = int(entries(car).size());
    return std::max(1, (n + 2 * kRowsPerPage - 1) / (2 * kRowsPerPage));
}

void Catalog::turn(const CarDef& car, int by) { spread = std::clamp(spread + by, 0, spreads(car) - 1); }

SDL_FRect Catalog::row_rect(int slot) {
    int page = slot / kRowsPerPage, row = slot % kRowsPerPage;
    float x = page == 0 ? 56.0f : 332.0f;
    return {x, 104.0f + float(row) * 40.0f, 240.0f, 36.0f};
}

const PartDef* Catalog::at(const CarDef& car, float x, float y) const {
    auto list = entries(car);
    for (int s = 0; s < 2 * kRowsPerPage; ++s) {
        size_t i = size_t(spread * 2 * kRowsPerPage + s);
        if (i >= list.size()) break;
        SDL_FRect r = row_rect(s);
        if (x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h) return list[i];
    }
    return nullptr;
}

}  // namespace gh
