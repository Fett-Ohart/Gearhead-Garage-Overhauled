#include "carshow.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "autocar.h"
#include "cardef.h"
#include "economy.h"
#include "mechanic.h"
#include "records.h"
#include "upgrades.h"

namespace gh::carshow {

namespace {
struct ThemeInfo { Theme t; const char* name; const char* about; const char* key; float w[4]; bool custom; };
// weights: condition, paint, parts, performance (they add up to 4, so a perfect score is 100)
const ThemeInfo kThemes[] = {
    {Theme::shine, "Show and Shine", "the judges look hardest at paint and shine", "shine", {1.2f, 1.4f, 0.8f, 0.6f}, false},
    {Theme::survivor, "Survivor Show", "the judges want every part the way it left the factory", "survivor", {1.1f, 0.7f, 1.8f, 0.4f}, false},
    {Theme::street, "Street Machines", "the judges want custom work: upgrades, wheels and stance", "street", {0.8f, 1.1f, 1.3f, 0.8f}, true},
    {Theme::dyno_day, "Dyno Day", "horsepower counts double, so bring a fresh dyno sheet", "dyno_day", {0.9f, 0.6f, 0.5f, 2.0f}, true},
    {Theme::holiday_lights, "Holiday Lights Show", "shine, plus extra points for holiday trim", "holiday_lights", {1.2f, 1.3f, 0.9f, 0.6f}, false},
    {Theme::creep_show, "Creep Show", "shine, plus extra points for spooky Halloween trim", "creep_show", {1.2f, 1.3f, 0.9f, 0.6f}, false},
};
const ThemeInfo& info(Theme t) { return kThemes[int(t)]; }
float clamp25(float v) { return std::clamp(v, 0.0f, 25.0f); }
std::string money(int v) {
    std::string s = std::to_string(std::max(0, v));
    for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ",");
    return "$" + s;
}
bool has(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
const char* place_word(int place) { return place == 1 ? "1st" : place == 2 ? "2nd" : place == 3 ? "3rd" : "no place"; }
}  // namespace

const char* theme_name(Theme t) { return info(t).name; }
const char* theme_about(Theme t) { return info(t).about; }
const char* theme_key(Theme t) { return info(t).key; }
const char* class_name(Cls c) {
    static const char* const n[] = {"Cars", "Trucks", "Bikes", "Off-Road", "Rigs"};
    return n[int(c)];
}
const char* parts_heading(Theme t) { return info(t).custom ? "Custom Work" : "Original Parts"; }

int show_day(int number) { return (std::max(1, number) - 1) * 28 + kShowDay; }
int flyer_day(int number) { return (std::max(1, number) - 1) * 28 + kFlyerDay; }
int next_show(int day) {
    int n = (std::max(1, day) - 1) / 28 + 1;
    if (show_day(n) < day) ++n;
    return n;
}

Plan plan(int number, int pc_month, const Opened& open) {
    Plan p;
    p.number = std::max(1, number);
    p.day = show_day(p.number);
    static const Theme kTurn[] = {Theme::shine, Theme::survivor, Theme::street, Theme::shine, Theme::dyno_day};
    p.theme = pc_month == 12 ? Theme::holiday_lights : pc_month == 10 ? Theme::creep_show : kTurn[(p.number - 1) % 5];
    p.classes = {Cls::cars, Cls::trucks};
    std::vector<Cls> more;
    if (open.bikes) more.push_back(Cls::bikes);
    if (open.offroad) more.push_back(Cls::offroad);
    if (open.rigs) more.push_back(Cls::rigs);
    if (!more.empty()) p.classes.push_back(more[size_t(p.number) % more.size()]);
    const int first = std::min(4000, 1000 + 250 * (p.number - 1));
    p.prize[0] = first;
    p.prize[1] = (first * 2 / 5) / 25 * 25;
    p.prize[2] = (first * 3 / 20) / 25 * 25;
    p.best_in_show = first;
    return p;
}

int class_prize(const Plan& p, Cls c, int place) {
    if (place < 1 || place > 3) return 0;
    const int v = p.prize[place - 1];
    return c == Cls::rigs ? v * 3 / 2 : v;
}

std::string flyer_text(const Plan& p) {
    std::string classes;
    for (size_t i = 0; i < p.classes.size(); ++i)
        classes += std::string(i ? (i + 1 == p.classes.size() ? " and " : ", ") : "") + class_name(p.classes[i]);
    return std::string("The ") + theme_name(p.theme) + " is at the Expo Hall on Day " + std::to_string(p.day) + ": " +
           theme_about(p.theme) + ". Classes: " + classes + ", one vehicle of yours in each. Entry " + money(kEntryFee) +
           " a vehicle. First in class pays " + money(p.prize[0]) + " and a trophy, and Best in Show pays " +
           money(p.best_in_show) + " more.";
}

bool class_of(const std::string& pc, const std::string& kind_id, Cls& out) {
    if (kind_id == "trailer") return false;
    if (pc == "truck" || pc == "suv" || pc == "van") out = Cls::trucks;
    else if (pc == "semi" || pc == "rv" || pc == "camper" || kind_id == "rig" || kind_id == "rv" || kind_id == "camper") out = Cls::rigs;
    else if (pc == "atv" || pc == "sxs" || pc == "kart" || pc == "minibike" || pc == "buggy") out = Cls::offroad;
    else if (pc.rfind("bike", 0) == 0 || pc == "scooter" || kind_id == "bike") out = Cls::bikes;
    else out = Cls::cars;
    return true;
}

int holiday_part(const std::string& part_name) {
    const std::string n = lower(part_name);
    for (const char* k : {"reindeer", "wreath", "string lights", "santa", "candy cane"})
        if (n.find(k) != std::string::npos) return 1;
    for (const char* k : {"pumpkin", "bat wing", "cobweb", "skull"})
        if (n.find(k) != std::string::npos) return 2;
    for (const char* k : {"bunny", "cupid", "heart lights", "parade flag", "parade streamer", "shamrock"})
        if (n.find(k) != std::string::npos) return 3;
    return 0;
}

Inputs inputs(const Auto& car, const OwnedCar& c) {
    Inputs in;
    in.condition = condition_percent(car);
    in.worn = std::clamp(c.worn, 0, 3);
    in.finish = c.finish;
    in.styled = !c.style.empty() || c.paint2 >= 0;
    for (const auto& f : car.fitted()) {
        if (!f.bolted) ++in.loose;
        const PartDef* d = car.def().part(f.id);
        if (!d) continue;
        (d->custom ? in.custom : in.stock) += 1;
        const int h = holiday_part(d->name);
        if (h == 1) ++in.holiday;
        else if (h == 2) ++in.spooky;
    }
    const Perf now = perf_scores(car, {in.worn, in.finish}), stock = stock_perf(car.def());
    in.hp = now.hp;
    in.hp_stock = stock.hp;
    in.handling = now.handling;
    in.handling_stock = stock.handling;
    in.looks = now.looks;
    in.looks_stock = stock.looks;
    in.comfort = now.comfort;
    in.dyno = c.dyno.ran();
    return in;
}

Score judge(const Inputs& in, Theme t) {
    const ThemeInfo& ti = info(t);
    Score s;
    s.condition = clamp25(25.0f * float(in.condition) / 100.0f - 1.5f * float(in.loose));
    static const float kWorn[4] = {20, 13, 7, 2};
    static const float kFinish[5] = {0, 3, 4, 2, 4};
    s.paint = clamp25(kWorn[std::clamp(in.worn, 0, 3)] + kFinish[std::clamp(in.finish, 0, 4)] + (in.styled ? 1.0f : 0.0f) +
                      std::clamp(float(in.looks - in.looks_stock) * 0.05f, 0.0f, 1.0f));
    const int parts = in.stock + in.custom;
    if (ti.custom) {
        s.parts = clamp25(6.0f + 2.0f * float(in.custom) + 0.4f * float(std::max(0, in.looks - in.looks_stock)) +
                          0.2f * float(std::max(0, in.handling - in.handling_stock)));
    } else {
        s.parts = parts > 0 ? clamp25(25.0f * float(in.stock) / float(parts)) : 0.0f;
    }
    if (in.hp < 0 || in.hp_stock <= 0) {  // no engine (a camper): the living area instead
        s.perf = clamp25(in.comfort >= 0 ? float(in.comfort) * 0.25f : 15.0f);
    } else {
        const float ratio = std::min(1.6f, float(in.hp) / float(in.hp_stock));
        s.perf = clamp25(12.0f * ratio + float(in.handling) * 0.1f);
        if (!in.dyno) {
            s.perf *= 0.7f;
            s.guessed = true;
        }
    }
    if (t == Theme::holiday_lights) s.bonus = std::min(6.0f, 2.0f * float(in.holiday));
    if (t == Theme::creep_show) s.bonus = std::min(6.0f, 2.0f * float(in.spooky));
    const float total = s.condition * ti.w[0] + s.paint * ti.w[1] + s.parts * ti.w[2] + s.perf * ti.w[3] + s.bonus;
    s.total = std::clamp(int(std::lround(total)), 0, 100);
    return s;
}

const std::vector<Regular>& regulars() {
    static const std::vector<Regular> r = {
        {"Dale Hutchins", Cls::cars, 2},  {"Rosa Delgado", Cls::cars, 1},   {"Earl Pruitt", Cls::trucks, 1},
        {"Tammy Boggs", Cls::cars, 0},    {"Marcus Reed", Cls::trucks, 2},  {"Gus Kowalski", Cls::trucks, 0},
        {"Wanda Fisk", Cls::bikes, 1},    {"Hector Ruiz", Cls::bikes, 2},   {"Bobbie Sims", Cls::offroad, 1},
        {"Lloyd Pettibone", Cls::offroad, 0}, {"Carla Nguyen", Cls::rigs, 2}, {"Vern Tolliver", Cls::rigs, 1},
    };
    return r;
}

Score rival_score(Theme t, int total, const std::function<float()>& rnd) {
    const ThemeInfo& ti = info(t);
    Score s;
    const float p = float(total) / 100.0f;
    float* cat[4] = {&s.condition, &s.paint, &s.parts, &s.perf};
    for (float* c : cat) *c = clamp25(25.0f * std::clamp(p + (rnd() - 0.5f) * 0.16f, 0.2f, 1.0f));
    float sum = s.condition * ti.w[0] + s.paint * ti.w[1] + s.parts * ti.w[2] + s.perf * ti.w[3];
    if (sum > 0)  // bring the four back to the total wanted
        for (float* c : cat) *c = clamp25(*c * float(total) / sum);
    s.total = std::clamp(int(std::lround(s.condition * ti.w[0] + s.paint * ti.w[1] + s.parts * ti.w[2] + s.perf * ti.w[3])), 0, 100);
    return s;
}

std::vector<Entrant> rivals(const Plan& p, Cls c, const std::function<float()>& rnd) {
    std::vector<const Regular*> pool;
    for (const auto& r : regulars())
        if (r.likes == c) pool.push_back(&r);
    for (const auto& r : regulars())  // others fill in, a different few each month
        if (r.likes != c) pool.push_back(&r);
    std::rotate(pool.begin() + std::min<long>(2, long(pool.size())),
                pool.begin() + std::min<long>(2 + (p.number % 7), long(pool.size())), pool.end());
    std::vector<Entrant> out;
    for (size_t i = 0; i < pool.size() && out.size() < size_t(kRivals); ++i) {
        const Regular& r = *pool[i];
        Entrant e;
        e.who = r.name;
        e.cls = c;
        const int base = 50 + 3 * std::min(p.number - 1, 12) + 5 * r.skill + (r.likes == c ? 2 : 0);
        const int total = std::clamp(base + int(std::lround((rnd() - 0.5f) * 14.0f)), 35, 96);
        e.score = rival_score(p.theme, total, rnd);
        out.push_back(std::move(e));
    }
    return out;
}

void rank(std::vector<Entrant>& all) {
    for (int c = 0; c < kClasses; ++c) {
        std::vector<Entrant*> in;
        for (auto& e : all)
            if (int(e.cls) == c) in.push_back(&e);
        std::stable_sort(in.begin(), in.end(), [](const Entrant* a, const Entrant* b) {
            if (a->score.total != b->score.total) return a->score.total > b->score.total;
            return !a->player() && b->player();
        });
        for (size_t i = 0; i < in.size(); ++i) in[i]->place = int(i) + 1;
    }
}

int best_in_show(const std::vector<Entrant>& all) {
    int best = -1;
    for (size_t i = 0; i < all.size(); ++i) {
        if (all[i].place != 1) continue;
        if (best < 0 || all[i].score.total > all[size_t(best)].score.total ||
            (all[i].score.total == all[size_t(best)].score.total && !all[i].player() && all[size_t(best)].player()))
            best = int(i);
    }
    return best;
}

Result record(Mechanic& m, const Plan& p, const std::vector<Entrant>& all) {
    Result r;
    const int bis = best_in_show(all);
    auto unlock = [&](const std::string& key) {
        if (has(m.unlocks, key)) return;
        m.unlocks.push_back(key);
        m.new_unlocks.push_back(key);
        r.unlocks.push_back(key);
    };
    for (size_t i = 0; i < all.size(); ++i) {
        const Entrant& e = all[i];
        if (!e.player()) continue;
        ++r.entries;
        r.best_score = std::max(r.best_score, e.score.total);
        const int prize = class_prize(p, e.cls, e.place);
        r.prize += prize;
        if (e.place >= 1 && e.place <= 3) ++r.trophies;
        if (e.place == 1) ++r.wins;
        if (int(i) == bis) {
            r.best_in_show = true;
            r.prize += p.best_in_show;
        }
        for (auto& c : m.cars)
            if (!c.job_car && c.career_num == e.car_num) {
                if (e.place >= 1 && e.place <= 3) ++c.show_trophies;
                c.show_best = std::max(c.show_best, e.score.total);
            }
    }
    r.fees = r.entries * kEntryFee;
    r.sweep = r.entries >= 3 && r.wins == r.entries;
    if (r.entries == 0) return r;
    m.cash += float(r.prize);
    econ::book(m, econ::line::shows, float(r.prize));
    add_stat(m, "earned", r.prize);
    add_stat(m, "shows_entered");
    add_stat(m, "show_entries", r.entries);
    add_stat(m, "show_trophies", r.trophies);
    add_stat(m, "show_wins", r.wins);
    if (r.best_in_show) add_stat(m, "show_best_in_show");
    if (r.sweep) add_stat(m, "show_sweep");
    best_stat(m, "show_best_score", r.best_score);
    unlock("decal:show_car");
    if (r.wins > 0) {
        add_stat(m, std::string("show:") + theme_key(p.theme), r.wins);
        unlock("decal:show_first_place");
        if (p.theme != Theme::shine) unlock(std::string("decal:show_") + theme_key(p.theme));
    }
    if (r.best_in_show) unlock("decal:best_in_show");
    return r;
}

std::string results_text(const Plan& p, const std::vector<Entrant>& all, const Result& r) {
    std::string t;
    const int bis = best_in_show(all);
    for (Cls c : p.classes) {
        const Entrant* top = nullptr;
        const Entrant* mine = nullptr;
        for (const auto& e : all) {
            if (e.cls != c) continue;
            if (e.place == 1) top = &e;
            if (e.player()) mine = &e;
        }
        if (!top) continue;
        t += std::string(class_name(c)) + ": ";
        if (mine && mine->place == 1) t += "your " + mine->vehicle + " took 1st with " + std::to_string(mine->score.total) + ".";
        else {
            t += top->who + (top->who.back() == 's' ? "' " : "'s ") + top->vehicle + " won with " + std::to_string(top->score.total) + ".";
            if (mine) t += std::string(" Yours came ") + place_word(mine->place) + " with " + std::to_string(mine->score.total) + ".";
        }
        t += "\n";
    }
    if (bis >= 0) {
        const Entrant& b = all[size_t(bis)];
        t += b.player() ? "Best in Show: your " + b.vehicle + "!\n" : "Best in Show: " + b.who + (b.who.back() == 's' ? "' " : "'s ") + b.vehicle + ".\n";
    }
    if (r.prize > 0) t += "Prize money: " + money(r.prize) + ".";
    else if (r.entries > 0) t += "No prize this time. There is always next month.";
    return t;
}

float trophy_price_factor(int trophies) { return 1.0f + 0.03f * float(std::clamp(trophies, 0, 5)); }

}  // namespace gh::carshow
