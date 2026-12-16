// The auction (Auction/auction.cpp, bidpane.cpp in the original): one car at a time on the block.
// Buying, the player bids against the floor; selling, the floor bids on the player's car. Prices go in
// $5 steps (0x425619). Bids open at a fifth of the car's worth and rise by 4% of it (at least $25);
// the original's own opening and step values weren't found, these keep a sale under half a minute. The floor's bidders each have a
// limit around what the car's parts are worth; when nobody has bid for a while the hammer falls.
#pragma once

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

namespace gh {

int round5(float dollars);  // to the nearest $5, like the original

class Auction {
public:
    enum class Mode { buying, selling };
    using Random = std::function<float()>;  // [0, 1)
    static constexpr float kTick = 0.75f;      // the floor thinks every 750 ms (0x2ee)
    static constexpr float kGoing = 6.0f;      // seconds without a new bid before it's sold

    // tight (Enhanced): fewer bargains and a little less for a car you sell, so flipping cars earns about half.
    void start(Mode mode, float value, const Random& rnd, int bidders = 4, bool tight = false);
    void tick(float dt, const Random& rnd);
    // The player bids the asking price. False when not allowed (selling, already highest, closed).
    bool player_bid();

    Mode mode() const { return mode_; }
    int price() const { return price_; }     // current bid
    int asking() const { return price_ + step(); }
    int step() const;
    bool open() const { return open_; }
    bool player_high() const { return high_ == 0; }
    bool has_bids() const { return high_ >= 0; }
    int high_bidder() const { return high_; }  // -1 nobody yet, 0 the player, 1.. a bidder on the floor
    float time_left() const { return time_left_; }
    float value() const { return value_; }
    // Job Timers Relaxed or Off (gap check A2): the floor thinks and the hammer waits this many times longer (1 to 3).
    void set_pace(float p) { pace_ = std::clamp(p, 1.0f, 3.0f); }
    float pace() const { return pace_; }
    float going() const { return kGoing * pace_; }  // seconds without a new bid before it's sold, at this pace
    int override_fee() const { return round5(float(price_) * 0.05f); }  // canceling a sale (5%)

private:
    Mode mode_ = Mode::buying;
    float value_ = 0;
    int price_ = 100;
    int high_ = -1;   // -1 nobody yet, 0 the player, 1.. a bidder on the floor
    bool open_ = false;
    float time_left_ = 0, think_ = 0;
    float pace_ = 1;
    std::vector<float> limits_;
};

// Enhanced themed sale days: now and then the floor sells only one kind of car for a whole visit (the banner
// names it). Barn Finds: any car, but rusty, more worn and with more missing, so cheaper.
// Farm Auction (tractor thread, L2): only tractors, now and then at planting and harvest (main.cpp rolls it);
// sale_day_fits can't tell a tractor from its name, so the caller checks the type (tractor_vehicle).
enum class SaleDay { none, trucks, muscle, barn, bikes, farm, haunted, clearance };
constexpr int kSaleDays = 8;
SaleDay roll_sale_day(float roll, float theme);  // roll < 0.2: a theme day, theme picks which (both 0..1)
// Bike Day takes only motorcycles; the other theme days only cars (barn finds and ordinary days take both).
bool sale_day_fits(SaleDay day, const std::string& folder, const std::string& name, bool bike = false);
// The same, and a vehicle the player tagged (C11: car.json "tags" "truck" / "muscle") fits that day whatever its name.
bool sale_day_fits_tagged(SaleDay day, const std::string& folder, const std::string& name, const std::vector<std::string>& tags,
                   bool bike = false);
// D4 holiday sales (Enhanced, Holiday Events: Full): Haunted Auction in Halloween week (always on Oct 31, else
// roll < 0.35), Boxing Day Clearance on Dec 26 (lots start at 80%). none on other days.
SaleDay holiday_sale_day(int year, int month, int day, float roll);
constexpr float kClearanceFactor = 0.8f;
// Black Friday, the day after Thanksgiving (4th Thursday of November): the Catalog sells parts at 20% off.
bool black_friday(int year, int month, int day);
constexpr float kBlackFridayFactor = 0.8f;
const char* sale_day_banner(SaleDay day);       // "AUCTION" on an ordinary day

}  // namespace gh
