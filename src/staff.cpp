#include "staff.h"

#include <algorithm>
#include <cmath>

namespace gh {

namespace {
const char* nature_key(StaffNature n) { return n == StaffNature::ambitious ? "ambitious" : n == StaffNature::lifer ? "lifer" : "steady"; }
StaffNature nature_of(const std::string& s) { return s == "ambitious" ? StaffNature::ambitious : s == "lifer" ? StaffNature::lifer : StaffNature::steady; }
StaffRole role_of(const std::string& s) { return s == "manager" ? StaffRole::manager : s == "driver" ? StaffRole::driver : StaffRole::crew; }
float clamp01(float v) { return std::isfinite(v) ? std::clamp(v, 0.0f, 1.0f) : 0.5f; }
}  // namespace

nlohmann::json Staff::to_json() const {
    nlohmann::json j = {{"id", id}, {"name", name}, {"person", person}, {"role", staff::role_key(role)}, {"nature", nature_key(nature)},
                        {"traits", traits}, {"rank", rank}, {"steps", steps}, {"skill", skill}, {"honesty", honesty}, {"loyalty", loyalty},
                        {"base_pay", base_pay}, {"share", share}, {"hired_day", hired_day}, {"jobs", jobs}, {"location", location},
                        {"bay", bay}, {"raise_asked", raise_asked}};
    if (!waiting.empty()) {
        j["waiting"] = nlohmann::json::array();
        for (const auto& d : waiting) {
            nlohmann::json dj = {{"id", d.id}, {"question", d.question}, {"due_day", d.due_day}, {"choices", nlohmann::json::array()}};
            for (const auto& c : d.choices) dj["choices"].push_back({{"label", c.label}, {"hint", c.hint}, {"effects", c.effects}});
            j["waiting"].push_back(dj);
        }
    }
    return j;
}

Staff Staff::from_json(const nlohmann::json& j) {
    Staff s;
    if (!j.is_object()) return s;
    s.id = j.value("id", std::string());
    s.name = j.value("name", std::string());
    s.person = j.value("person", std::string());
    s.role = role_of(j.value("role", std::string("crew")));
    s.nature = nature_of(j.value("nature", std::string("steady")));
    if (j.contains("traits") && j["traits"].is_array())
        for (const auto& t : j["traits"]) if (t.is_string()) s.traits.push_back(t.get<std::string>());
    s.rank = std::clamp(j.value("rank", 0), 0, 6);
    s.steps = std::clamp(j.value("steps", 0), 0, 9);
    s.skill = clamp01(j.value("skill", 0.5f));
    s.honesty = clamp01(j.value("honesty", 0.8f));
    s.loyalty = clamp01(j.value("loyalty", 0.3f));
    s.base_pay = std::max(0.0f, j.value("base_pay", 0.0f));
    s.share = clamp01(j.value("share", 0.0f));
    s.hired_day = std::max(0, j.value("hired_day", 0));
    s.jobs = std::max(0, j.value("jobs", 0));
    s.location = std::max(-1, j.value("location", -1));
    s.bay = std::clamp(j.value("bay", -1), -1, 3);
    s.raise_asked = j.value("raise_asked", false);
    if (j.contains("waiting") && j["waiting"].is_array())
        for (const auto& dj : j["waiting"]) {
            if (!dj.is_object()) continue;
            StaffDecision d;
            d.id = dj.value("id", std::string());
            d.question = dj.value("question", std::string());
            d.due_day = dj.value("due_day", 0);
            if (dj.contains("choices") && dj["choices"].is_array())
                for (const auto& cj : dj["choices"])
                    if (cj.is_object()) d.choices.push_back({cj.value("label", std::string()), cj.value("hint", std::string()), cj.value("effects", nlohmann::json::object())});
            if (!d.id.empty() && !d.choices.empty()) s.waiting.push_back(std::move(d));
        }
    return s;
}

namespace staff {

const char* role_key(StaffRole r) { return r == StaffRole::manager ? "manager" : r == StaffRole::driver ? "driver" : "crew"; }

std::string skill_hint(const Staff& s, int days) {
    if (days < 7) return "Too soon to tell.";
    const float v = s.skill;
    if (days < 21) return v > 0.6f ? "Seems to know the work." : v < 0.35f ? "Still finding their feet." : "Doing all right.";
    return v > 0.8f ? "One of the best you've seen." : v > 0.6f ? "Good, steady hands." : v > 0.4f ? "Gets it done." : v > 0.2f ? "Needs watching." : "Struggles with most of it.";
}

std::string honesty_hint(const Staff& s, int days) {
    if (days < 14) return "Hard to read.";
    const float v = s.honesty;
    if (days < 35) return v > 0.5f ? "Nothing to worry about so far." : "The numbers don't always add up.";
    return v > 0.8f ? "Straight as they come." : v > 0.5f ? "Honest enough." : v > 0.3f ? "Money goes missing now and then." : "Something's off.";
}

float fair_pay(int rank) {
    static const float pay[] = {60, 90, 130, 180, 240, 300, 360};
    return pay[std::clamp(rank, 0, 6)];
}

void week_loyalty(Staff& s, float paid, float fair) {
    const float ratio = fair > 0 ? paid / fair : 1.0f;
    float d = ratio >= 1.0f ? 0.02f + 0.03f * std::min(1.0f, ratio - 1.0f) : -0.06f * (1.0f - ratio);
    if (s.nature == StaffNature::lifer && d > 0) d *= 1.5f;
    if (s.nature == StaffNature::ambitious && d > 0) d *= 0.7f;
    s.loyalty = clamp01(s.loyalty + d);
}

nlohmann::json answer(Staff& s, const std::string& decision_id, int choice) {
    for (auto it = s.waiting.begin(); it != s.waiting.end(); ++it) {
        if (it->id != decision_id) continue;
        const int k = std::clamp(choice, 0, int(it->choices.size()) - 1);
        nlohmann::json e = it->choices[size_t(k)].effects;
        s.waiting.erase(it);
        return e;
    }
    return nlohmann::json::object();
}

std::vector<nlohmann::json> expire(Staff& s, int day) {
    std::vector<nlohmann::json> out;
    for (auto it = s.waiting.begin(); it != s.waiting.end();) {
        if (it->due_day > 0 && day > it->due_day) {
            out.push_back(it->choices.front().effects);
            it = s.waiting.erase(it);
        } else {
            ++it;
        }
    }
    return out;
}

std::string next_id(const std::vector<Staff>& all, StaffRole role) {
    const std::string pre = role == StaffRole::manager ? "mgr_" : role == StaffRole::driver ? "drv_" : "crew_";
    int n = 1;
    for (const auto& s : all)
        if (s.id.rfind(pre, 0) == 0) n = std::max(n, std::atoi(s.id.c_str() + pre.size()) + 1);
    return pre + std::to_string(n);
}

}  // namespace staff
}  // namespace gh
