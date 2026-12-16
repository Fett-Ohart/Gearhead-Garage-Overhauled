#include "crew.h"
#include "rarehires.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "autocar.h"
#include "flips.h"
#include "personmaker.h"
#include "shopbays.h"

namespace gh::crew {

namespace {

using nlohmann::json;

json& state(Mechanic& m) {
    if (!m.crew.is_object()) m.crew = json::object();
    return m.crew;
}
const json* field(const Mechanic& m, const char* k) {
    if (!m.crew.is_object()) return nullptr;
    auto it = m.crew.find(k);
    return it == m.crew.end() ? nullptr : &*it;
}
bool has_trait(const Staff& s, const char* t) { return std::find(s.traits.begin(), s.traits.end(), t) != s.traits.end(); }
float r01(const Rng& rnd) { float v = rnd ? rnd() : 0.5f; return std::isfinite(v) ? std::clamp(v, 0.0f, 0.9999f) : 0.5f; }
int roll_rank(float r, bool magazine) {
    // Mostly rookies in the local paper (C11); the trade magazine reaches people with years behind them (P3).
    static const float paper[] = {0.45f, 0.70f, 0.90f, 0.98f};
    static const float mag[] = {0.15f, 0.40f, 0.75f, 0.93f};
    const float* t = magazine ? mag : paper;
    for (int i = 0; i < 4; ++i) if (r < t[i]) return i;
    return 4;
}
const char* const kTraits[] = {"careful", "fast", "bodywork", "engines", "brakes", "quiet", "chatty", "tidy"};

Staff new_person(Mechanic& m, int day, int rank, const Rng& rnd) {
    Staff s;
    s.id = staff::next_id(m.staff, StaffRole::crew);
    // Ids stay unique across the ads too.
    for (const auto& a : ads(m))
        if (a.who.id.rfind("crew_", 0) == 0) {
            const int n = std::atoi(a.who.id.c_str() + 5);
            const int mine = std::atoi(s.id.c_str() + 5);
            if (n >= mine) s.id = "crew_" + std::to_string(n + 1);
        }
    const uint32_t seed = uint32_t(day) * 7919u + uint32_t(r01(rnd) * 1e6f);
    const PersonLook look = new_own_person(seed);
    s.name = person_name(look);
    s.person = "seed:" + std::to_string(seed);
    s.role = StaffRole::crew;
    const float n = r01(rnd);
    s.nature = n < 0.5f ? StaffNature::ambitious : n < 0.85f ? StaffNature::steady : StaffNature::lifer;
    s.rank = rank;
    s.skill = std::clamp(0.15f + 0.17f * float(rank) + (r01(rnd) - 0.5f) * 0.25f, 0.05f, 0.95f);
    s.honesty = std::clamp(0.55f + r01(rnd) * 0.45f, 0.0f, 1.0f);
    s.loyalty = s.nature == StaffNature::lifer ? 0.4f : 0.3f;
    const int nt = r01(rnd) < 0.6f ? 1 : 2;
    while (int(s.traits.size()) < nt) {
        const char* t = kTraits[size_t(r01(rnd) * float(std::size(kTraits)))];
        if (!has_trait(s, t)) s.traits.push_back(t);
    }
    return s;
}

}  // namespace

const char* rank_name(int rank) {
    static const char* const n[] = {"Learning", "Novice", "Handy", "Expert", "Mekada", "Master Mekada", "Grand Mekada"};
    return n[std::clamp(rank, 0, 6)];
}

std::string rank_label(const Staff& s) {
    static const char* kSteps[3] = {"I", "II", "III"};
    return std::string(rank_name(s.rank)) + " " + kSteps[std::clamp(s.steps, 0, 2)];
}

std::vector<Ad> ads(const Mechanic& m) {
    std::vector<Ad> v;
    if (const json* a = field(m, "ads"); a && a->is_array())
        for (const auto& j : *a) {
            if (!j.is_object()) continue;
            Ad ad;
            ad.who = Staff::from_json(j.value("who", json::object()));
            ad.ask = std::clamp(j.value("ask", 0.35f), 0.05f, 0.9f);
            ad.until = j.value("until", 0);
            ad.source = j.value("source", std::string("paper"));
            if (!ad.who.id.empty()) v.push_back(std::move(ad));
        }
    return v;
}

void set_ads(Mechanic& m, const std::vector<Ad>& a) {
    json arr = json::array();
    for (const auto& ad : a) arr.push_back({{"who", ad.who.to_json()}, {"ask", ad.ask}, {"until", ad.until}, {"source", ad.source}});
    state(m)["ads"] = arr;
}

float fair_share(int rank) { return 0.15f + 0.03f * float(std::clamp(rank, 0, 6)); }  // of the fee; the parts are yours to buy

int max_crew(const Mechanic& m) { return std::max(0, m.bays - 1); }

std::vector<Staff*> crew(Mechanic& m) {
    std::vector<Staff*> v;
    for (auto& s : m.staff) if (s.role == StaffRole::crew) v.push_back(&s);
    return v;
}

Staff* in_bay(Mechanic& m, int bay) {
    for (auto& s : m.staff) if (s.role == StaffRole::crew && s.bay == bay && bay >= 0) return &s;
    return nullptr;
}

void weekly_ads(Mechanic& m, int day, bool magazine, float rating, bool winter, const Rng& rnd, const std::vector<OwnPerson>& own_people,
                const std::vector<Face>& faces) {
    std::vector<Ad> v;
    for (auto& a : ads(m)) if (a.until >= day) v.push_back(std::move(a));
    set_ads(m, v);
    // P1: 0-3 replies. Winter thins them out (P4), a good name brings one more by word of mouth (P5).
    const float r = r01(rnd);
    int n = r < 0.2f ? 0 : r < 0.55f ? 1 : r < 0.85f ? 2 : 3;
    if (winter && r01(rnd) < 0.5f) n = std::max(0, n - 1);
    if (magazine) n = std::min(3, n + 1);
    std::vector<std::pair<Staff, std::string>> fresh;
    for (int i = 0; i < n; ++i) fresh.push_back({new_person(m, day, roll_rank(r01(rnd), magazine), rnd), magazine && i == n - 1 ? "magazine" : "paper"});
    if (rating > 0.6f && r01(rnd) < (rating - 0.5f)) {
        Staff s = new_person(m, day, std::min(4, roll_rank(r01(rnd), true)), rnd);
        s.honesty = std::max(s.honesty, 0.8f);
        fresh.push_back({s, "word"});
    }
    // The player's own made people marked for crew ads show up now and then, once each.
    if (!own_people.empty() && r01(rnd) < 0.25f) {
        const OwnPerson& o = own_people[size_t(r01(rnd) * float(own_people.size()))];
        const std::string pid = "own:" + o.stem;
        bool seen = false;
        for (const auto& s : m.staff) seen |= s.person == pid;
        for (const auto& a : v) seen |= a.who.person == pid;
        if (!seen && !o.name.empty()) {
            Staff s = new_person(m, day, roll_rank(r01(rnd), magazine), rnd);
            s.name = o.name;
            s.person = pid;
            fresh.push_back({s, "paper"});
        }
    }
    // Painted faces: never one already met this career (hired, replied, or gone).
    std::set<std::string> used;
    for (const auto& st : m.staff) used.insert(st.person);
    for (const auto& a : v) used.insert(a.who.person);
    for (const auto& f : former(m)) used.insert(f.person);
    for (auto& [s, src] : fresh) {
        if (s.person.rfind("own:", 0) == 0) continue;
        const bool want = s.rank >= 2;
        std::vector<const Face*> pick, any;
        for (const auto& f : faces)
            if (!used.count(f.id)) { any.push_back(&f); if (f.seasoned == want) pick.push_back(&f); }
        const auto& from = pick.empty() ? any : pick;
        if (from.empty()) continue;
        const Face* f = from[std::min(from.size() - 1, size_t(r01(rnd) * float(from.size())))];
        s.person = f->id;
        if (!f->name.empty()) s.name = f->name;
        used.insert(f->id);
    }
    for (auto& [s, src] : fresh) {
        Ad ad;
        ad.who = s;
        int next = std::atoi(staff::next_id(m.staff, StaffRole::crew).c_str() + 5);  // ids unique over hires and replies
        for (const auto& a : v) if (a.who.id.rfind("crew_", 0) == 0) next = std::max(next, std::atoi(a.who.id.c_str() + 5) + 1);
        ad.who.id = "crew_" + std::to_string(next);
        // Fair asks sit near the rank's share; now and then someone asks far too much (P2).
        const float fair = fair_share(s.rank);
        ad.ask = r01(rnd) < 0.15f ? std::min(0.85f, fair * (2.2f + r01(rnd) * 0.8f)) : std::clamp(fair + (r01(rnd) - 0.5f) * 0.05f, 0.1f, 0.5f);
        ad.until = day + 10;
        ad.source = src;
        v.push_back(std::move(ad));
    }
    while (v.size() > 6) v.erase(v.begin());
    set_ads(m, v);
}

bool hire(Mechanic& m, size_t k, int day) {
    std::vector<Ad> v = ads(m);
    if (k >= v.size() || int(crew(m).size()) >= max_crew(m)) return false;
    int bay = -1;
    for (int pass = 0; pass < 2 && bay < 0; ++pass)  // a full bay first; the bike side bay (G9) when it's the only one free
        for (int b = m.bays - 1; b >= 0 && bay < 0; --b)
            if (!in_bay(m, b) && (pass == 1 || !bays::is_bike_bay(m, b))) bay = b;
    if (bay < 0) return false;
    Staff s = v[k].who;
    s.id = staff::next_id(m.staff, StaffRole::crew);
    s.share = v[k].ask;
    s.hired_day = day;
    s.bay = bay;
    if (s.share > fair_share(s.rank) + 0.02f) s.loyalty = std::min(1.0f, s.loyalty + 0.1f);
    m.staff.push_back(std::move(s));
    v.erase(v.begin() + long(k));
    set_ads(m, v);
    return true;
}

void leave(Mechanic& m, const std::string& id, const std::string& why, int day) {
    auto it = std::find_if(m.staff.begin(), m.staff.end(), [&](const Staff& s) { return s.id == id; });
    if (it == m.staff.end()) return;
    if (it->bay >= 0) clear_work(m, it->bay);
    flips::drop(m, id);  // a flip they had going is sold as it stands
    json& f = state(m)["former"];
    if (!f.is_array()) f = json::array();
    f.push_back({{"name", it->name}, {"person", it->person}, {"why", why}, {"rank", it->rank}, {"jobs", it->jobs}, {"day", day}});
    while (f.size() > 40) f.erase(f.begin());
    m.staff.erase(it);
}

void fire(Mechanic& m, const std::string& id) { leave(m, id, "let go", m.cal_day); }

void fit_bays(Mechanic& m) {
    std::vector<std::string> gone;
    for (const Staff* s : crew(m)) if (s->bay >= m.bays) gone.push_back(s->id);
    for (const auto& id : gone) leave(m, id, "let go", m.cal_day);
}

std::vector<Former> former(const Mechanic& m) {
    std::vector<Former> v;
    if (const json* f = field(m, "former"); f && f->is_array())
        for (const auto& j : *f)
            if (j.is_object())
                v.push_back({j.value("name", std::string()), j.value("person", std::string()), j.value("why", std::string()),
                             j.value("rank", 0), j.value("jobs", 0), j.value("day", 0)});
    return v;
}

Work work(const Mechanic& m, int bay) {
    Work w;
    if (const json* a = field(m, "work"); a && a->is_array())
        for (const auto& j : *a)
            if (j.is_object() && j.value("bay", -1) == bay) {
                w.id = j.value("id", std::string());
                w.bay = bay;
                w.need = j.value("need", 0.0f);
                w.done = j.value("done", 0.0f);
                w.fee = j.value("fee", 0.0f);
                w.redo = j.value("redo", 0);
            }
    return w;
}

void clear_work(Mechanic& m, int bay) {
    json& a = state(m)["work"];
    if (!a.is_array()) { a = json::array(); return; }
    for (size_t i = a.size(); i-- > 0;)
        if (a[i].is_object() && a[i].value("bay", -1) == bay) a.erase(i);
}

void set_work(Mechanic& m, const Work& w) {
    clear_work(m, w.bay);
    if (w.bay < 0) return;
    state(m)["work"].push_back({{"id", w.id}, {"bay", w.bay}, {"need", w.need}, {"done", w.done}, {"fee", w.fee}, {"redo", w.redo}});
}

float job_seconds(const Staff& s, float fee, int parts, int bolts) {
    // Your own pace is about 10 s a part plus 1.5 s a bolt; a rookie takes nearly twice that, a Mekada a little longer.
    float t = parts > 0 ? std::clamp((float(parts) * 10.0f + float(bolts) * 1.5f) * (2.0f - s.skill), 60.0f, 2400.0f)
                        : std::clamp(fee * 0.5f, 300.0f, 2400.0f) * (1.6f - s.skill);
    if (has_trait(s, "fast")) t *= 0.8f;
    if (has_trait(s, "careful")) t *= 1.1f;
    return t * rarehires::speed_factor(s);  // N3 slow old-timer, N5 fast prodigy
}

JobSize job_size(const Job& j, const CarDef& def) {
    JobSize z;
    for (const auto& q : j.start) {
        if (q.type != 0) continue;
        const PartDef* d = def.part(q.subject);
        if (!d) continue;
        ++z.parts;
        z.bolts += int(d->bolts.size());
        z.cost += q.condition < 0 ? d->cost_max : repair_cost(*d, q.condition, 0);
    }
    return z;
}

void start_work(Mechanic& m, int bay, float fee, const JobSize& size) {
    Staff* s = in_bay(m, bay);
    if (!s) return;
    m.cash -= std::max(0.0f, size.cost);
    Work w;
    w.id = s->id;
    w.bay = bay;
    w.fee = fee;
    w.need = job_seconds(*s, fee, size.parts, size.bolts);
    set_work(m, w);
}

float botch_chance(const Staff& s) {
    float c = std::max(0.02f, 0.25f * (1.0f - s.skill) - 0.03f * float(s.rank));
    if (has_trait(s, "careful")) c *= 0.5f;
    return std::min(0.6f, c * rarehires::botch_factor(s));  // N2/N5: the teen early on and the prodigy slip up more
}

std::vector<Step> tick(Mechanic& m, int player_bay, const Rng& rnd) {
    std::vector<Step> out;
    for (Staff* s : crew(m)) {
        if (s->bay < 0 || s->bay == player_bay) continue;
        Work w = work(m, s->bay);
        if (w.bay < 0 || w.need <= 0) continue;
        w.done += 1.0f;
        if (w.done >= w.need) {
            // N7: a slip-up sends the job back to 40% and costs a part (only twice per job, then it gets done).
            if (w.redo < 2 && r01(rnd) < botch_chance(*s)) {
                w.done = w.need * 0.4f;
                ++w.redo;
                set_work(m, w);
                out.push_back({s->bay, true, std::round(w.fee * 0.1f)});
                continue;
            }
            out.push_back({s->bay, false, 0});
        }
        set_work(m, w);
    }
    return out;
}

Paid job_paid(Mechanic& m, int bay, float fee) {
    Paid p;
    Staff* s = in_bay(m, bay);
    clear_work(m, bay);
    if (!s) { p.yours = fee; return p; }
    p.name = s->name;
    fee *= rarehires::fee_factor(m, *s, m.cal_day);  // N4: a few customers grumble at first
    p.theirs = std::round(fee * s->share);
    p.yours = fee - p.theirs;
    ++s->jobs;
    // R1: steps inside a rank; higher ranks take more jobs per step. Three steps make the next rank (Mekada caps crew).
    const int per_step = std::max(2, int(float(2 + 2 * s->rank) * rarehires::learn_factor(m, *s) + 0.5f));
    if (s->jobs % per_step == 0 && s->rank < 4) {
        if (++s->steps >= 3) {
            s->steps = 0;
            ++s->rank;
            s->raise_asked = false;
            s->skill = std::min(0.97f, s->skill + 0.08f);
            p.ranked_up = true;
        } else {
            s->skill = std::min(0.97f, s->skill + 0.02f);
        }
    }
    // C10: at most once per rank, and only when paid under the market.
    if (!s->raise_asked && s->share + 0.01f < fair_share(s->rank) && s->jobs >= 3 && s->loyalty < 0.8f) {  // N8: loyal hires don't ask
        s->raise_asked = true;
        p.asks_raise = true;
    }
    return p;
}

std::vector<std::string> weekly(Mechanic& m, int day, const Rng& rnd) {
    std::vector<std::string> going;
    for (Staff* s : crew(m)) {
        staff::week_loyalty(*s, s->share, fair_share(s->rank));
        s->loyalty = std::min(1.0f, s->loyalty + rarehires::loyalty_boost(*s));  // N8
        if (day - s->hired_day < 14) continue;
        if (const float pc = rarehires::poach_chance(*s); pc > 0 && r01(rnd) < pc) { going.push_back(s->id); continue; }  // N5
        if (s->loyalty >= 0.8f) continue;  // N8: high loyalty, no leaving
        // C1: leaving is rare and mostly the ambitious ones at Expert or better who don't feel tied to the shop.
        float chance = 0;
        if (s->nature == StaffNature::ambitious && s->rank >= 3) chance = 0.05f * (1.0f - s->loyalty);
        if (s->nature == StaffNature::ambitious) chance += 0.02f * float(std::min(3, flips::scores(m, s->id)));  // F7: good flippers get ideas
        else if (s->nature == StaffNature::steady && s->rank >= 2 && s->loyalty < 0.25f) chance = 0.03f;
        if (chance > 0 && r01(rnd) < chance) going.push_back(s->id);
    }
    return going;
}

std::vector<std::string> retiring(Mechanic& m, int day) {
    std::vector<std::string> v;
    for (Staff* s : crew(m))
        if ((s->nature == StaffNature::lifer && s->rank >= 4 && day - s->hired_day >= 336 && rarehires::kind_of(*s) != "teen") ||
            rarehires::retires(*s, day))  // N3: the old-timer after about four months; the teen stays
            v.push_back(s->id);
    return v;
}

}  // namespace gh::crew
