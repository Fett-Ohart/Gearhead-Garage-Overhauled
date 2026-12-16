#include "catalog.h"

#include <cctype>

#include <algorithm>
#include <regex>

namespace gh {

std::vector<const PartDef*> Catalog::entries(const CarDef& car) const {
    std::vector<const PartDef*> out;
    if (tab < 1 || tab > 3 || packages) return out;  // K1: the pages show the packages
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

const std::vector<std::pair<std::string, std::vector<std::string>>>& package_list() {
    // Append only: a customer's package wish keeps the index.
    static const std::vector<std::pair<std::string, std::vector<std::string>>> k = {
        {"Street Package", {"Cold Air Intake|Aluminum Intake|Performance Air (Filter|Cleaner)", "Headers", "Cat-Back Exhaust|Sport Exhaust|Side Pipes"}},
        {"Show Package", {"Chrome.*Bumper", "Whitewall", "Fuzzy Dice"}},
        {"Work Package", {"Tow Hitch", "^Light Bar$", "Heavy-Duty Battery|Auxiliary Battery|Transmission Cooler"}},
        {"Track Package", {"Turbo Kit|Supercharger", "Strut Tower Brace", "ECU Tune Chip", "Big Brake|Carbon Brake"}},
        {"Police Package", {"Police Light Bar", "Push Bar", "Spotlight", "Siren Speaker", "Partition"}},
        {"Fire Chief Package", {"Fire Chief Light Bar", "Push Bar", "Spotlight", "Siren Speaker"}},
        {"Taxi Package", {"Taxi Sign", "Taxi Meter", "Partition"}},
        {"Ambulance Package", {"Ambulance Light Bar", "Siren Speaker", "Rear Step"}},
        {"Tow Truck Package", {"Wrecker Boom", "Wheel Lift", "^Light Bar$"}},
        {"50s Cruiser Package", {"Fender Skirts", "Continental Kit", "Lake Pipes", "Whitewall"}},
        {"70s Muscle Package", {"Rear Window Louvers", "Hood Pins", "Hood Scoop", "Rear Spoiler"}},
        {"Tuner Package", {"Underglow Kit", "Ground Effects", "Clear Tail Lights", "Rear Spoiler"}},
    };
    return k;
}

std::string package_name(int index) {
    const auto& l = package_list();
    return index >= 0 && index < int(l.size()) ? l[size_t(index)].first : std::string("Package");
}

std::vector<Package> packages_for(const CarDef& car) {
    std::vector<Package> out;
    const auto& l = package_list();
    for (int i = 0; i < int(l.size()); ++i) {
        Package pk;
        pk.index = i;
        pk.name = l[size_t(i)].first;
        uint64_t used = 0;
        int roles = 0;
        bool first = false;
        for (size_t r = 0; r < l[size_t(i)].second.size(); ++r) {
            const std::regex re(l[size_t(i)].second[r], std::regex::icase);
            bool found = false;
            for (const auto& p : car.parts) {
                if (!p.custom || p.cost_max <= 0 || !std::regex_search(p.name, re)) continue;
                if (std::find(pk.parts.begin(), pk.parts.end(), p.id) != pk.parts.end()) { found = true; continue; }
                if (p.mutex & used) continue;  // one of a kind: the left and right bumper both, never two bumpers on one end
                pk.parts.push_back(p.id);
                used |= p.mutex;
                found = true;
            }
            if (found) { ++roles; if (r == 0) first = true; }
        }
        if (first && roles >= 2) out.push_back(std::move(pk));
    }
    return out;
}

Grade grade_of(float wiggle) { return wiggle <= -0.3f ? Grade::budget : wiggle >= 0.2f ? Grade::performance : Grade::factory; }

const char* grade_name(Grade g) { return g == Grade::budget ? "Budget" : g == Grade::performance ? "Performance" : "Factory"; }

float grade_price(Grade g) { return g == Grade::budget ? 0.6f : g == Grade::performance ? 1.4f : 1.0f; }

float grade_wiggle(Grade g, float r) {
    r = std::clamp(r, 0.0f, 1.0f);
    return g == Grade::budget ? -0.44f + 0.08f * r : g == Grade::performance ? 0.26f + 0.08f * r : -0.1f + 0.2f * r;
}

int grade_wear(Grade g, float r) { return g == Grade::budget ? (r < 0.5f ? 2 : 1) : g == Grade::performance ? (r < 0.5f ? 0 : 1) : 1; }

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
