// Private buyers (Enhanced, not in the original): a car in the lot marked For Sale now and then draws a buyer
// at a calm moment (walking into the Workshop, a job just paid; never in the middle of a job). Buyers are a
// gamble against the auction: lowballers (35%, 30-65% of what the auction would likely pay), fair (40%,
// 80-110%), generous (20%, 120-160%) and the odd bonehead (5%, up to twice). About one buyer in three wants
// something done first (a part fixed up, a missing part fitted, fresh paint), paying for the car as it will be;
// sold as is, they pay less. Their words hint at which kind they are.
#pragma once

#include <string>

#include <nlohmann/json.hpp>

namespace gh {

class Auto;
struct OwnedCar;

enum class BuyerKind { lowball, fair, generous, bonehead };
enum class BuyerChange { none, fix_part, add_part, fresh_paint };

struct BuyerOffer {
    BuyerKind kind = BuyerKind::fair;
    BuyerChange change = BuyerChange::none;
    int car_num = 0;      // the car (OwnedCar::career_num)
    int part = -1;        // the part to fix up or fit (fix_part / add_part)
    float amount = 0;     // paid for the car with the change done (or as it is, with no change)
    float as_is = 0;      // a change buyer's price without the change
    std::string face;     // customer picture (jobs/random/...)
    int words = 0;        // which of the kind's lines they said
    int taste = 0;        // Enhanced: a PaintTaste the car's look pleases (painttaste.h), 0 none; already in amount

    nlohmann::json to_json() const;
    static BuyerOffer from_json(const nlohmann::json& j);
};

constexpr int kBuyerMinJobs = 2;          // jobs paid between one buyer and the next
constexpr float kBuyerChance = 1.0f / 8;  // at each calm moment after that
bool buyer_comes(int jobs_since_buyer, float roll);
BuyerKind roll_buyer_kind(float r);
float buyer_factor(BuyerKind k, float r);  // times what the auction would likely pay
// What the auction would likely pay for the car as it is (parts worth, less for tired paint).
float auction_estimate(const Auto& car, int worn);
// A buyer for this car; roll() gives numbers in [0, 1).
template <class Roll> BuyerOffer make_buyer_offer(const Auto& car, const OwnedCar& c, Roll roll);
BuyerOffer make_buyer_offer_with(const Auto& car, const OwnedCar& c, float r_kind, float r_amount, float r_change,
                                 float r_pick, float r_words);
// The buyer's words: the offer, and what they want done first. part_name: the part's name for the change.
std::string buyer_text(const BuyerOffer& o, const std::string& car_name, const std::string& part_name);
// The Difficulty box of the buyer's card: how much work their change is (None for a straight offer).
const char* buyer_work(const BuyerOffer& o);
// The change is done on the car (worn: its paint age).
bool buyer_change_done(const BuyerOffer& o, const Auto& car, int worn);

template <class Roll> BuyerOffer make_buyer_offer(const Auto& car, const OwnedCar& c, Roll roll) {
    const float a = roll(), b = roll(), d = roll(), e = roll(), f = roll();
    return make_buyer_offer_with(car, c, a, b, d, e, f);
}

}  // namespace gh
