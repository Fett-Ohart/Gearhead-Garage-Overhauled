#include "buyers.h"
#include "changes.h"
#include "painttaste.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "autocar.h"
#include "career.h"
#include "mechanic.h"
#include "logbook.h"

namespace gh {

nlohmann::json BuyerOffer::to_json() const {
    return {{"kind", int(kind)}, {"change", int(change)}, {"car", car_num}, {"part", part}, {"amount", amount},
            {"as_is", as_is}, {"face", face}, {"words", words}, {"taste", taste}};
}

BuyerOffer BuyerOffer::from_json(const nlohmann::json& j) {
    BuyerOffer o;
    if (!j.is_object()) return o;
    auto num = [&](const char* k, int lo, int hi, int def) {
        return j.contains(k) && j[k].is_number_integer() ? std::clamp(j[k].get<int>(), lo, hi) : def;
    };
    o.kind = BuyerKind(num("kind", 0, 3, 1));
    o.change = BuyerChange(num("change", 0, 3, 0));
    o.car_num = num("car", 0, 1 << 30, 0);
    o.part = num("part", -1, 1 << 30, -1);
    o.words = num("words", 0, 99, 0);
    o.taste = num("taste", 0, 5, 0);
    auto money = [&](const char* k) {
        const float v = j.contains(k) && j[k].is_number() ? j[k].get<float>() : 0.0f;
        return std::isfinite(v) ? std::clamp(v, 0.0f, 1e7f) : 0.0f;
    };
    o.amount = money("amount");
    o.as_is = money("as_is");
    if (j.contains("face") && j["face"].is_string()) o.face = j["face"].get<std::string>();
    return o;
}

bool buyer_comes(int jobs_since_buyer, float roll) { return jobs_since_buyer >= kBuyerMinJobs && roll < kBuyerChance; }

BuyerKind roll_buyer_kind(float r) {
    if (r < 0.35f) return BuyerKind::lowball;
    if (r < 0.75f) return BuyerKind::fair;
    if (r < 0.95f) return BuyerKind::generous;
    return BuyerKind::bonehead;
}

float buyer_factor(BuyerKind k, float r) {
    r = std::clamp(r, 0.0f, 1.0f);
    switch (k) {
    case BuyerKind::lowball: return 0.30f + 0.35f * r;
    case BuyerKind::fair: return 0.80f + 0.30f * r;
    case BuyerKind::generous: return 1.20f + 0.40f * r;
    case BuyerKind::bonehead: return 1.60f + 0.40f * r;
    }
    return 1;
}

float auction_estimate(const Auto& car, int worn) { return car_value(car) * paint_value_factor(worn); }

namespace {
float round5(float v) { return std::round(v / 5.0f) * 5.0f; }
}

BuyerOffer make_buyer_offer_with(const Auto& car, const OwnedCar& c, float r_kind, float r_amount, float r_change,
                                 float r_pick, float r_words) {
    BuyerOffer o;
    o.kind = roll_buyer_kind(r_kind);
    o.car_num = c.career_num;
    o.words = int(std::clamp(r_words, 0.0f, 0.999f) * 3);
    const float factor = buyer_factor(o.kind, r_amount) * logbook::resale_factor(c);  // a full logbook adds a little
    const float now = auction_estimate(car, c.worn);
    float after = now;
    if (r_change < 1.0f / 3) {
        // what could be asked for: worn stock parts, missing stock parts, tired paint
        std::vector<std::pair<BuyerChange, int>> asks;
        for (const auto& f : car.fitted())
            if (const PartDef* d = car.def().part(f.id); d && !d->custom && f.condition < 3) asks.push_back({BuyerChange::fix_part, f.id});
        Auto full(car.def());
        full.fill_stock(3);
        for (const auto& f : full.fitted())
            if (!car.is_fitted(f.id) && !car.conflict(f.id) && !car.stood_in(f.id)) asks.push_back({BuyerChange::add_part, f.id});
        if (c.worn > 0) asks.push_back({BuyerChange::fresh_paint, -1});
        if (!asks.empty()) {
            const auto& [ch, id] = asks[std::min(asks.size() - 1, size_t(std::clamp(r_pick, 0.0f, 1.0f) * float(asks.size())))];
            o.change = ch;
            o.part = id;
            const PartDef* d = id >= 0 ? car.def().part(id) : nullptr;
            const FittedPart* f = id >= 0 ? car.find(id) : nullptr;
            if (ch == BuyerChange::fix_part && d && f) after = now + (part_value(*d, 3, f->wiggle) - part_value(*d, f->condition, f->wiggle)) * paint_value_factor(c.worn);
            else if (ch == BuyerChange::add_part && d) after = now + part_value(*d, 3, 0) * paint_value_factor(c.worn);
            else if (ch == BuyerChange::fresh_paint) after = car_value(car);
        }
    }
    o.amount = std::max(5.0f, round5(after * factor));
    o.as_is = o.change == BuyerChange::none ? o.amount : std::max(5.0f, round5(now * factor * 0.85f));
    return o;
}

std::string buyer_text(const BuyerOffer& o, const std::string& car_name, const std::string& part_name) {
    static const char* lines[4][3] = {
        {"I'll be honest, this %car has seen better days. Best I can do is %amount, cash.",
         "Times are tight, friend. %amount for the %car, take it or leave it.",
         "That %car is a lot of work. I'll go %amount and not a penny more."},
        {"That %car looks about right for what it is. I can pay %amount.",
         "I've been looking around. %amount seems fair for your %car.",
         "Nice enough %car. How does %amount sound?"},
        {"I've been hunting for a %car like this for years! %amount, today.",
         "My dad had a %car just like this one. I'll give you %amount for it.",
         "Now that's a %car! I'd gladly pay %amount."},
        {"Whoa, is this %car the real deal? %amount, no questions asked!",
         "I don't know much about cars, but this %car is AWESOME. %amount?",
         "My buddy says a %car is worth a fortune. I'll give you %amount!"},
    };
    auto money = [](float v) { return "$" + std::to_string(int(std::lround(v))); };
    std::string t = lines[int(o.kind)][std::clamp(o.words, 0, 2)];
    auto put = [&](const std::string& key, const std::string& val) {
        for (size_t p; (p = t.find(key)) != std::string::npos;) t.replace(p, key.size(), val);
    };
    put("%car", car_name);
    put("%amount", money(o.amount));
    if (o.taste > 0) t = std::string(paint_taste_line(PaintTaste(o.taste))) + " " + t;
    switch (o.change) {
    case BuyerChange::fix_part: t += " But I'd want the " + part_name + " fixed up like new."; break;
    case BuyerChange::add_part: t += " But it needs a " + part_name + " on it first."; break;
    case BuyerChange::fresh_paint: t += " But I'd want a fresh coat of paint on it."; break;
    case BuyerChange::none: break;
    }
    fix_articles(t);  // "an Oil Pan", "an Indycar Racer"
    return t;  // the as-is price comes up if the player says no (it does not fit in the box with the rest)
}

const char* buyer_work(const BuyerOffer& o) {
    switch (o.change) {
    case BuyerChange::none: return "None";
    case BuyerChange::fix_part:
    case BuyerChange::fresh_paint: return "Easy";
    case BuyerChange::add_part: return "Medium";
    }
    return "";
}

bool buyer_change_done(const BuyerOffer& o, const Auto& car, int worn) {
    switch (o.change) {
    case BuyerChange::none: return true;
    case BuyerChange::fix_part: {
        const FittedPart* f = car.find(o.part);
        return f && f->condition >= 3;
    }
    case BuyerChange::add_part: return car.is_fitted(o.part) || car.conflict(o.part) || car.stood_in(o.part);
    case BuyerChange::fresh_paint: return worn == 0;
    }
    return false;
}

}  // namespace gh
