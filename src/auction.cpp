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
    time_left_ = kGoing * 2;  // a little longer before the first bid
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
    while (think_ >= kTick && open_) {
        think_ -= kTick;
        // Someone on the floor who isn't already highest and can still go higher may bid.
        std::vector<int> keen;
        for (size_t i = 0; i < limits_.size(); ++i)
            if (high_ != int(i) + 1 && limits_[i] >= float(asking())) keen.push_back(int(i) + 1);
        if (!keen.empty() && rnd() < 0.6f) {
            high_ = keen[std::min(keen.size() - 1, size_t(rnd() * float(keen.size())))];
            price_ = asking();
            time_left_ = kGoing;
        }
    }
    if (time_left_ <= 0) open_ = false;
}

bool Auction::player_bid() {
    if (!open_ || mode_ != Mode::buying || high_ == 0) return false;
    price_ = asking();
    high_ = 0;
    time_left_ = kGoing;
    return true;
}

}  // namespace gh
