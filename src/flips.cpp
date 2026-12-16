#include "flips.h"

#include <algorithm>
#include <cmath>

#include "staff.h"

namespace gh::flips {

namespace {

nlohmann::json& list(Mechanic& m) {
    if (!m.crew.is_object()) m.crew = nlohmann::json::object();
    if (!m.crew.contains("flips") || !m.crew["flips"].is_array()) m.crew["flips"] = nlohmann::json::array();
    return m.crew["flips"];
}
nlohmann::json to_json(const Flip& f) {
    return {{"staff", f.staff}, {"folder", f.folder}, {"name", f.name}, {"full", f.full}, {"budget", f.budget}, {"paid", f.paid},
            {"parts", f.parts}, {"worth", f.worth}, {"need", f.need}, {"done", f.done}, {"trouble", f.trouble}, {"found", f.found},
            {"extra", f.extra}, {"offer", f.offer}, {"state", int(f.state)}, {"day", f.day}, {"hint", f.hint}};
}
Flip from_json(const nlohmann::json& j) {
    Flip f;
    f.staff = j.value("staff", std::string());
    f.folder = j.value("folder", std::string());
    f.name = j.value("name", std::string());
    f.full = j.value("full", false);
    f.budget = j.value("budget", 0.0f);
    f.paid = j.value("paid", 0.0f);
    f.parts = j.value("parts", 0.0f);
    f.worth = j.value("worth", 0.0f);
    f.need = j.value("need", 0.0f);
    f.done = j.value("done", 0.0f);
    f.trouble = j.value("trouble", 0);
    f.found = j.value("found", false);
    f.extra = j.value("extra", 0.0f);
    f.offer = j.value("offer", 0.0f);
    f.state = State(std::clamp(j.value("state", 0), 0, 2));
    f.day = j.value("day", 0);
    f.hint = j.value("hint", std::string());
    return f;
}
void put(Mechanic& m, const Flip& f) {
    auto& a = list(m);
    for (auto& j : a)
        if (j.value("staff", std::string()) == f.staff) { j = to_json(f); return; }
    a.push_back(to_json(f));
}
void erase(Mechanic& m, const std::string& staff) {
    auto& a = list(m);
    for (size_t i = 0; i < a.size(); ++i)
        if (a[i].value("staff", std::string()) == staff) { a.erase(i); return; }
}
Staff* hire(Mechanic& m, const std::string& id) {
    for (auto& s : m.staff) if (s.id == id) return &s;
    return nullptr;
}
float r01(const Rng& r) { return std::clamp(r ? r() : 0.5f, 0.0f, 0.999f); }
// parts the plan needs, as a share of the car's worth done
float parts_share(bool full) { return full ? 0.22f : 0.10f; }
// what the finished car sells for, as a share of its worth done
float sale_share(bool full) { return full ? 0.92f : 0.62f; }
std::string first_name(const std::string& n) { return n.substr(0, n.find(' ')); }

}  // namespace

std::vector<Flip> all(const Mechanic& m) {
    std::vector<Flip> v;
    if (m.crew.is_object() && m.crew.contains("flips") && m.crew["flips"].is_array())
        for (const auto& j : m.crew["flips"]) if (j.is_object()) v.push_back(from_json(j));
    return v;
}

std::optional<Flip> of(const Mechanic& m, const std::string& staff) {
    for (const auto& f : all(m)) if (f.staff == staff) return f;
    return std::nullopt;
}

float buy_price(float worth_done, float skill, float roll) {
    // rough cars go for a quarter to half of their done-up worth; a good eye finds the low end more often
    const float t = std::clamp(roll * (1.25f - 0.6f * std::clamp(skill, 0.0f, 1.0f)), 0.0f, 1.0f);
    return std::round(worth_done * (0.24f + 0.24f * t) / 50.0f) * 50.0f;
}

bool start(Mechanic& m, const std::string& staff, float budget, bool full, const std::vector<Candidate>& offered, int day, const Rng& rnd) {
    Staff* s = hire(m, staff);
    if (!s || of(m, staff) || offered.empty()) return false;
    struct Pick { const Candidate* c; float price, score; };
    std::vector<Pick> fits;
    for (const auto& c : offered) {
        const float price = buy_price(c.worth_done, s->skill, r01(rnd));
        const float cost = price + c.worth_done * parts_share(full);
        if (price <= 0 || cost > budget) continue;
        // the deal: what it should bring less what it costs; a rookie's judgment is noisier
        const float gain = c.worth_done * sale_share(full) - cost;
        fits.push_back({&c, price, gain * (1.0f + (r01(rnd) - 0.5f) * (1.2f - s->skill))});
    }
    if (fits.empty()) return false;
    const Pick best = *std::max_element(fits.begin(), fits.end(), [](const Pick& a, const Pick& b) { return a.score < b.score; });
    if (m.cash < best.price) return false;
    Flip f;
    f.staff = staff;
    f.folder = best.c->folder;
    f.name = best.c->name;
    f.full = full;
    f.budget = budget;
    f.paid = best.price;
    f.worth = best.c->worth_done * sale_share(full);
    f.need = std::clamp(best.c->worth_done / 10000.0f * (full ? 1500.0f : 600.0f), full ? 900.0f : 300.0f, full ? 5400.0f : 2400.0f);
    // F2: about 1 in 5 hides trouble (fewer for a skilled eye), about 1 in 8 is better than it looked
    const float r = r01(rnd);
    const float pit = 0.24f - 0.12f * s->skill;
    f.trouble = r < pit ? -1 : r > 1.0f - 0.12f ? 1 : 0;
    f.day = day;
    f.hint = "Just bought it.";
    m.cash -= best.price;
    put(m, f);
    return true;
}

float parts_left(const Flip& f) {
    if (f.state != State::working) return 0.0f;
    return std::max(0.0f, f.worth / sale_share(f.full) * parts_share(f.full) - f.parts);
}

float use_spares(Mechanic& m, const std::string& staff, float value) {
    auto list = all(m);
    for (auto& f : list)
        if (f.staff == staff) {
            const float v = std::clamp(value, 0.0f, parts_left(f));
            if (v <= 0) return 0.0f;
            f.parts += v;
            f.hint = "Using spares off your shelves.";
            put(m, f);
            return v;
        }
    return 0.0f;
}

float progress(const Flip& f) { return f.need > 0 ? std::clamp(f.done / f.need, 0.0f, 1.0f) : 0.0f; }

float as_is(const Flip& f) {
    // the rough price back, less a little, plus some of what the work has added
    const float p = progress(f);
    return std::round((f.paid * 0.85f + std::max(0.0f, f.worth - f.paid) * p * 0.55f) / 10.0f) * 10.0f;
}

std::vector<std::string> tick(Mechanic& m, const std::string& staff, float seconds, const Rng& rnd) {
    std::vector<std::string> news;
    auto all_f = all(m);
    auto it = std::find_if(all_f.begin(), all_f.end(), [&](const Flip& f) { return f.staff == staff; });
    Staff* s = hire(m, staff);
    if (it == all_f.end() || !s || it->state != State::working) return news;
    Flip f = *it;
    const std::string who = first_name(s->name);
    const float before = progress(f);
    f.done += seconds * (0.6f + 0.2f * float(s->rank)) * (0.8f + 0.4f * s->skill);
    // parts are bought as the work goes
    const float parts_target = f.worth / sale_share(f.full) * parts_share(f.full) * progress(f);
    if (parts_target > f.parts) { m.cash -= parts_target - f.parts; f.parts = parts_target; }
    const float p = progress(f);
    if (before < 0.34f && p >= 0.34f && !f.found) {
        f.found = true;
        if (f.trouble < 0) {
            f.extra = std::round(f.worth * (0.18f + 0.2f * r01(rnd)) / 10.0f) * 10.0f;
            f.worth *= 0.9f;
            f.hint = "Found more rust under it than it showed.";
            if (f.paid + f.parts + f.extra + f.worth * 0.15f > f.budget) {
                f.state = State::needs_ok;
                news.push_back(who + "'s flip, the " + f.name + ", needs $" + std::to_string(int(f.extra)) + " more in parts than the budget. Pay it or sell it as it stands.");
            } else {
                m.cash -= f.extra;
                f.parts += f.extra;
                f.extra = 0;
                news.push_back(who + " says the " + f.name + " is a lot rustier underneath than it looked. It'll cost more.");
            }
        } else if (f.trouble > 0) {
            f.worth *= 1.15f + 0.15f * r01(rnd);
            f.hint = "Cleaner underneath than it looked.";
            news.push_back(who + " says the " + f.name + " is cleaner underneath than it looked.");
        } else {
            f.hint = "Coming along.";
        }
    }
    if (before < 0.75f && p >= 0.75f && f.state == State::working) f.hint = "Nearly done.";
    if (p >= 1.0f && f.state == State::working) {
        f.state = State::ready;
        f.hint = "Done. Thinks it'll bring about $" + std::to_string(int(std::round(f.worth / 100) * 100)) + ".";
        // F8: a loyal hire, or a lifer, sometimes wants to keep it
        if (r01(rnd) < 0.15f + 0.3f * s->loyalty + (s->nature == StaffNature::lifer ? 0.15f : 0.0f))
            f.offer = std::round((f.paid + f.parts + std::max(0.0f, f.worth - f.paid - f.parts) * 0.75f) / 50.0f) * 50.0f;
        news.push_back(who + " finished the " + f.name + ". It's ready to sell" + (f.offer > 0 ? ", and " + who + " would like to buy it." : "."));
    }
    put(m, f);
    return news;
}

bool approve(Mechanic& m, const std::string& staff) {
    auto v = all(m);
    for (auto& f : v)
        if (f.staff == staff && f.state == State::needs_ok) {
            if (m.cash < f.extra) return false;
            m.cash -= f.extra;
            f.parts += f.extra;
            f.budget = std::max(f.budget, f.paid + f.parts + f.worth * 0.15f);
            f.extra = 0;
            f.state = State::working;
            f.hint = "Back on it.";
            put(m, f);
            return true;
        }
    return false;
}

Sale sell(Mechanic& m, const std::string& staff, bool to_them, const Rng& rnd) {
    Sale out;
    const auto v = all(m);
    auto it = std::find_if(v.begin(), v.end(), [&](const Flip& f) { return f.staff == staff; });
    if (it == v.end()) return out;
    const Flip f = *it;
    Staff* s = hire(m, staff);
    out.name = f.name;
    if (to_them && f.offer > 0) out.price = f.offer;
    else if (f.state == State::ready) out.price = std::round(f.worth * (0.88f + 0.24f * r01(rnd)) / 10.0f) * 10.0f;
    else out.price = as_is(f);
    out.profit = out.price - f.paid - f.parts;
    // F4: their share of a profit, none of a loss
    out.theirs = out.profit > 0 && s ? std::round(out.profit * s->share) : 0;
    m.cash += out.price - out.theirs;
    out.big_score = out.profit >= 5000;
    out.money_pit = out.profit <= -1500;
    if (out.big_score) m.stats["flip_big_score"] += 1;  // F6 badges
    if (out.money_pit) m.stats["flip_money_pit"] += 1;
    m.stats["flips"] += 1;
    if (s) {
        if (out.big_score) {
            auto& sc = m.crew["flip_scores"];
            if (!sc.is_object()) sc = nlohmann::json::object();
            sc[staff] = sc.value(staff, 0) + 1;
        }
        if (to_them) s->loyalty = std::min(1.0f, s->loyalty + 0.1f);
    }
    const std::string who = s ? first_name(s->name) : std::string("Your hire");
    char b[256];
    if (to_them) std::snprintf(b, sizeof b, "%s bought the %s for $%d.", who.c_str(), f.name.c_str(), int(out.price));
    else if (out.profit >= 0)
        std::snprintf(b, sizeof b, "The %s sold for $%d: $%d profit, $%d of it to %s.", f.name.c_str(), int(out.price), int(out.profit), int(out.theirs), who.c_str());
    else std::snprintf(b, sizeof b, "The %s sold for $%d: a $%d loss, all yours.", f.name.c_str(), int(out.price), int(-out.profit));
    out.line = b;
    erase(m, staff);
    return out;
}

int scores(const Mechanic& m, const std::string& staff) {
    if (!m.crew.is_object() || !m.crew.contains("flip_scores") || !m.crew["flip_scores"].is_object()) return 0;
    return m.crew["flip_scores"].value(staff, 0);
}

void drop(Mechanic& m, const std::string& staff) {
    const auto v = all(m);
    for (const auto& f : v)
        if (f.staff == staff) { m.cash += as_is(f); erase(m, staff); return; }
}

}  // namespace gh::flips
