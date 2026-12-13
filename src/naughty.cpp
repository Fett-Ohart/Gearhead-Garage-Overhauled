#include "naughty.h"

#include <algorithm>

#include "autocar.h"
#include "cardef.h"
#include "jobgen.h"
#include "mechanic.h"
#include "settings.h"

namespace gh::naughty {

namespace {
double stat(const Mechanic& m, const char* k) {
    auto it = m.stats.find(k);
    return it == m.stats.end() ? 0 : it->second;
}
template <class T> bool has(const std::vector<T>& v, const T& x) { return std::find(v.begin(), v.end(), x) != v.end(); }
}  // namespace

const std::vector<int>& part_ids() {
    static const std::vector<int> ids = {194, 195, 196, 197, 198, 180, 199, 1092, 1093, 1094, 181, 182, 183, 184};
    return ids;
}
const std::vector<int>& krampus_fit() {
    static const std::vector<int> ids = {194, 195, 196, 197, 198, 180, 1092, 1093};
    return ids;
}
const std::vector<int>& krampus_remove() {
    static const std::vector<int> ids = {1001, 1002, 191};  // the skis (rails swap them), the stock lanterns
    return ids;
}
const std::vector<std::string>& paints() {
    static const std::vector<std::string> p = {"krampus_black", "coal_dust", "naughty_red", "brimstone", "krampus_fur", "frostbite"};
    return p;
}
const char* krampus_paint() { return "krampus_black"; }

int make_krampus(Auto& a, int condition) {
    const CarDef& def = a.def();
    std::vector<FittedPart> parts = a.fitted();
    auto drop = [&](int id) { std::erase_if(parts, [&](const FittedPart& f) { return f.id == id; }); };
    for (int id : krampus_remove()) drop(id);
    int added = 0;
    for (int id : krampus_fit()) {
        const PartDef* d = def.part(id);
        if (!d) continue;
        if (d->mutex)
            std::erase_if(parts, [&](const FittedPart& f) {
                const PartDef* o = def.part(f.id);
                return o && o->id != id && (o->mutex & d->mutex);
            });
        drop(id);
        FittedPart f;
        f.id = id;
        f.condition = condition;
        parts.push_back(f);
        ++added;
    }
    a.set_fitted(std::move(parts));
    return added;
}

bool takes_it(const Mechanic& m, int car_id, int month, int hour, float roll) {
    return car_id == kSantaCarId && month == 12 && hour >= 0 && hour < 4 && !m.sandbox && stat(m, "shafted_by_santa") < 1 &&
           roll < kChance;
}
void mark_taken(Mechanic& m) {
    m.stats["shafted_by_santa"] = 1;
    m.stats["naughty_sorry_at"] = double(m.completed_job_count() + m.random_done + kJobsUntilSorry);
}
bool sorry_due(const Mechanic& m) {
    return stat(m, "shafted_by_santa") >= 1 && stat(m, "naughty_sorry") < 1 &&
           double(m.completed_job_count() + m.random_done) >= stat(m, "naughty_sorry_at");
}
void mark_sorry(Mechanic& m) { m.stats["naughty_sorry"] = 1; }

std::string tab_note(float pick) {
    static const char* v[] = {
        "Ho ho ho! Put it on my tab. -S.",
        "Ho ho ho! Had to fly. Put it on my tab, there's a good elf. -S.",
        "Ho ho ho! Lovely work. Bill the North Pole. Put it on my tab. -S.",
    };
    return v[std::min(2, int(std::max(0.0f, pick) * 3))];
}
std::string sorry_note(float pick) {
    static const char* v[] = {
        "Ho ho... ho. About that bill. Mrs. Claus found out. Let's just say I won't be coming down any chimneys for a while. "
        "She had words. Several. Some I didn't know she knew. Please accept this as my apology. Don't tell the reindeer. -S.",
        "Ahem. Mrs. Claus has explained the difference between naughty and nice to me. At length. With the rolling pin "
        "pointed my way. I've been sleeping in the reindeer barn. This one's yours, with my apologies. -S.",
        "Ho... ho. Mrs. Claus read me the riot act, then read it again in case I missed a page. No cookies till Easter. "
        "I believe this squares us. Please never mention it at the North Pole. -S.",
    };
    return v[std::min(2, int(std::max(0.0f, pick) * 3))];
}

bool open(const Settings& s) { return has(s.secrets, std::string(kSecret)); }
void open_for_good(Settings& s) { if (!open(s)) s.secrets.push_back(kSecret); }

bool grant(Mechanic& m) {
    bool added = false;
    if (!has(m.unlocks, std::string(kDecalUnlock))) { m.unlocks.push_back(kDecalUnlock); m.new_unlocks.push_back(kDecalUnlock); added = true; }
    for (const auto& p : paints()) if (!has(m.paints, p)) { m.paints.push_back(p); added = true; }
    return added;
}

}  // namespace gh::naughty
