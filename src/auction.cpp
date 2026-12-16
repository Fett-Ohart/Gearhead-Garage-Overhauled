#include "auction.h"

#include <algorithm>
#include <cmath>

namespace gh {

int round5(float dollars) {
    int tens = int(dollars / 10.0f);
    return tens * 10 + (dollars / 10.0f - float(tens) < 0.5f ? 0 : 5);
}

void Auction::start(Mode mode, float value, const Random& rnd, int bidders, bool tight) {
    mode_ = mode;
    value_ = std::max(value, 200.0f);
    // Opening bid and bid step scale with the car, so a sale takes seconds rather than minutes.
    price_ = std::max(100, round5(value_ * 0.2f));
    high_ = -1;
    open_ = true;
    time_left_ = going() * 2;  // a little longer before the first bid
    think_ = 0;
    limits_.clear();
    // Buying: the floor stops somewhere around the parts' worth, so bargains happen. Selling: a fixed-up
    // car can fetch a bit more than its parts.
    float lo = mode == Mode::buying ? 0.45f : 0.7f, hi = mode == Mode::buying ? 1.0f : 1.2f;
    if (tight) { lo = mode == Mode::buying ? 0.55f : 0.68f; hi = mode == Mode::buying ? 1.0f : 1.08f; }  // flips earn about half
    for (int i = 0; i < bidders; ++i) limits_.push_back(value_ * (lo + (hi - lo) * rnd()));
}

int Auction::step() const { return std::max(25, round5(value_ * 0.04f)); }

void Auction::tick(float dt, const Random& rnd) {
    if (!open_) return;
    time_left_ -= dt;
    think_ += dt;
    while (think_ >= kTick * pace_ && open_) {
        think_ -= kTick * pace_;
        // Someone on the floor who isn't already highest and can still go higher may bid.
        std::vector<int> keen;
        for (size_t i = 0; i < limits_.size(); ++i)
            if (high_ != int(i) + 1 && limits_[i] >= float(asking())) keen.push_back(int(i) + 1);
        if (!keen.empty() && rnd() < 0.6f) {
            high_ = keen[std::min(keen.size() - 1, size_t(rnd() * float(keen.size())))];
            price_ = asking();
            time_left_ = going();
        }
    }
    if (time_left_ <= 0) open_ = false;
}

bool Auction::player_bid() {
    if (!open_ || mode_ != Mode::buying || high_ == 0) return false;
    price_ = asking();
    high_ = 0;
    time_left_ = going();
    return true;
}

SaleDay roll_sale_day(float roll, float theme) {
    if (roll >= 0.2f) return SaleDay::none;
    return theme < 0.3f ? SaleDay::trucks : theme < 0.6f ? SaleDay::muscle : theme < 0.8f ? SaleDay::bikes : SaleDay::barn;
}

namespace {
int weekday(int y, int m, int d) {  // 0 Sunday .. 6 Saturday (Sakamoto)
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}
}  // namespace

SaleDay holiday_sale_day(int year, int month, int day, float roll) {
    if (month == 12 && day == 26) return SaleDay::clearance;
    if (month == 10 && (day == 31 || (day >= 24 && roll < 0.35f))) return SaleDay::haunted;
    return SaleDay::none;
}

bool black_friday(int year, int month, int day) {
    if (month != 11) return false;
    const int first_thu = 1 + (4 - weekday(year, 11, 1) + 7) % 7;
    return day == first_thu + 21 + 1;
}

namespace {
bool name_has(const std::string& name, std::initializer_list<const char*> words) {
    std::string n;
    for (char c : name) n += char(c >= 'A' && c <= 'Z' ? c + 32 : c);
    n = " " + n + " ";
    for (const char* w : words)
        if (n.find(w) != std::string::npos) return true;
    return false;
}
}  // namespace

bool sale_day_fits(SaleDay day, const std::string& folder, const std::string& name, bool bike) {
    if (day == SaleDay::bikes) return bike;
    if (bike && day != SaleDay::none && day != SaleDay::barn && day != SaleDay::clearance) return false;
    switch (day) {
    case SaleDay::none:
    case SaleDay::bikes:
    case SaleDay::barn: return true;
    case SaleDay::farm: return false;  // the caller takes tractors (tractor_vehicle)
    case SaleDay::clearance: return true;
    case SaleDay::haunted:  // spooky: hearses, big old land yachts, black-hearted muscle
        if (folder == "coachman_hearse" || folder == "dbuggy" || folder == "tbird" || folder == "torino" || folder == "cab" ||
            folder == "chrysler_300" || folder == "plymouth_prowler_2002")
            return true;
        return name_has(name, {"hearse", "cadillac", "lincoln", "packard", "imperial", "prowler", "phantom", "ghost", "wraith",
                               "fury", "demon", "doom", "reaper"});
    case SaleDay::trucks:
        if (folder == "F350" || folder == "bronco" || folder == "ecoline" || folder == "f150") return true;
        return name_has(name, {"truck", "pickup", " van", "f-150", "f150", "f-250", "f-350", "silverado", "sierra", " ram ",
                               "tacoma", "tundra", "titan", "ranger", "colorado", "frontier", "bronco", "blazer",
                               "explorer", "tahoe", "suburban", "jeep", "wrangler", "4runner", "durango", "dakota"});
    case SaleDay::muscle:
        if (folder == "Mustang" || folder == "cammod" || folder == "torino" || folder == "tbird") return true;
        return name_has(name, {"mustang", "camaro", "charger", "challenger", "gto", "corvette", "firebird", "chevelle",
                               "torino", "thunderbird", "cuda", "barracuda", "nova", "cutlass", "trans am", "shelby"});
    }
    return true;
}

bool sale_day_fits_tagged(SaleDay day, const std::string& folder, const std::string& name, const std::vector<std::string>& tags,
                   bool bike) {
    const char* want = day == SaleDay::trucks ? "truck" : day == SaleDay::muscle ? "muscle" : nullptr;
    if (want && !bike && std::find(tags.begin(), tags.end(), want) != tags.end()) return true;
    return sale_day_fits(day, folder, name, bike);
}

const char* sale_day_banner(SaleDay day) {
    switch (day) {
    case SaleDay::trucks: return "TRUCK DAY";
    case SaleDay::muscle: return "MUSCLE CAR DAY";
    case SaleDay::barn: return "BARN FINDS";
    case SaleDay::bikes: return "BIKE DAY";
    case SaleDay::farm: return "FARM AUCTION";
    case SaleDay::haunted: return "HAUNTED AUCTION";
    case SaleDay::clearance: return "BOXING DAY CLEARANCE";
    default: return "AUCTION";
    }
}

}  // namespace gh
