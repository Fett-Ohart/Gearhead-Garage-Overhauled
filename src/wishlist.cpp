#include "wishlist.h"

#include <algorithm>

#include "yardstock.h"

namespace gh::wishlist {

int find(const Mechanic& m, int car_id, int part_id) {
    for (size_t i = 0; i < m.wishlist.size(); ++i)
        if (m.wishlist[i].car_id == car_id && m.wishlist[i].part_id == part_id) return int(i);
    return -1;
}

int toggle(Mechanic& m, int car_id, int part_id) {
    const int i = find(m, car_id, part_id);
    if (i >= 0) {
        m.wishlist.erase(m.wishlist.begin() + i);
        return 0;
    }
    if (int(m.wishlist.size()) >= kMax) return -1;
    m.wishlist.push_back({car_id, part_id, {}});
    return 1;
}

std::vector<int> models(const Mechanic& m) {
    std::vector<int> out;
    for (const auto& w : m.wishlist)
        if (std::find(out.begin(), out.end(), w.car_id) == out.end()) out.push_back(w.car_id);
    return out;
}

namespace {
void match(const Mechanic& m, const OwnedPart& p, const std::string& place, int where, const std::string& key,
           std::vector<Find>& out) {
    if (p.condition < 1) return;
    const int w = find(m, p.car_id, p.id);
    if (w < 0) return;
    for (auto& f : out)  // one find per wish and place: the best one
        if (f.wish == size_t(w) && f.place == place) {
            if (p.condition > f.condition) { f.condition = p.condition; f.where = where; f.key = key; }
            return;
        }
    out.push_back({size_t(w), place, where, p.condition, key});
}
}  // namespace

std::vector<Find> in_yard(const Mechanic& m) {
    std::vector<Find> out;
    for (const auto& wr : m.wrecks)
        for (const auto& p : wr.parts)
            match(m, p, "yard", wr.slot, "yard:" + std::to_string(wr.slot) + ":" + std::to_string(wr.arrived), out);
    return out;
}

std::vector<Find> in_store(const Mechanic& m) {
    std::vector<Find> out;
    for (size_t i = 0; i < m.store.size(); ++i) match(m, m.store[i].part, "store", int(i), "store", out);
    return out;
}

std::vector<Find> on_car(const Mechanic& m, int car_id, const std::vector<std::pair<int, int>>& parts, const std::string& tag) {
    std::vector<Find> out;
    for (const auto& [id, cond] : parts) {
        OwnedPart q;
        q.id = id;
        q.car_id = car_id;
        q.condition = cond;
        match(m, q, "auction", -1, "auction:" + tag, out);
    }
    return out;
}

std::vector<Find> fresh(const Mechanic& m, const std::vector<Find>& all) {
    std::vector<Find> out;
    for (const auto& f : all)
        if (f.wish < m.wishlist.size() && m.wishlist[f.wish].told != f.key) out.push_back(f);
    return out;
}

void mark_told(Mechanic& m, const Find& f) {
    if (f.wish < m.wishlist.size()) m.wishlist[f.wish].told = f.key;
}

std::string place_text(const Find& f) {
    if (f.place == "yard") return "In the JunkYard, row " + std::to_string(f.where / yardstock::kPerRow + 1);
    if (f.place == "auction") return "On the Auction block";
    if (f.place == "store") return "On your StoreRoom shelf";
    if (f.place == "pile") return "In your Sell Pile";
    return "";
}

}  // namespace gh::wishlist
