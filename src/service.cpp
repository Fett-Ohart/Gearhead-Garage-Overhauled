#include "service.h"

#include "economy.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>

#include "autocar.h"
#include "kinds.h"

namespace gh::service {

namespace {
size_t pick(size_t n, const JobRandom& rnd) { return n ? std::min(n - 1, size_t(rnd() * float(n))) : 0; }
bool has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }
// how often each comes in (oil changes are the bread and butter)
const std::map<std::string, float> kWeight = {{"oil", 30}, {"brakes", 20}, {"battery", 14}, {"wipers", 10}, {"coolant", 12}, {"plugs", 14}};
}  // namespace

const std::vector<std::string>& keys() {
    static const std::vector<std::string> k = {"oil", "brakes", "battery", "wipers", "coolant", "plugs"};
    return k;
}

std::string of(const PartDef& d) {
    if (d.custom) return "";  // an upgrade is not a service part
    const std::string& n = d.name;
    if (has(n, "Oil Filter") || n == "Engine Oil") return "oil";
    if (has(n, "Brake Pads") || has(n, "Brake Shoes")) return "brakes";  // semis run air drums: shoes
    if (n == "Battery") return "battery";
    if (has(n, "Wiper Blade")) return "wipers";
    if (n == "Coolant") return "coolant";
    if (has(n, "Spark Plug")) return "plugs";
    return "";
}

std::vector<std::string> offered(const CarDef& def) {
    std::vector<std::string> out;
    for (const auto& k : keys())
        for (const auto& p : def.parts)
            if (of(p) == k) { out.push_back(k); break; }
    return out;
}

float chance(int skill) {
    static const float c[] = {0.22f, 0.18f, 0.15f, 0.12f, 0.10f};
    return c[std::clamp(skill, 0, 4)];
}

std::string words(const std::string& k) {
    if (k == "oil") return "an oil change";
    if (k == "brakes") return "new brakes";
    if (k == "battery") return "a new battery";
    if (k == "wipers") return "new wiper blades";
    if (k == "coolant") return "a coolant flush";
    if (k == "plugs") return "new spark plugs";
    return "a service";
}

std::vector<std::string> job_services(const Job& j) {
    std::vector<std::string> out;
    if (!j.talk.is_object() || !j.talk.contains("service") || !j.talk["service"].is_string()) return out;
    std::string s = j.talk["service"].get<std::string>();
    for (size_t a = 0; a < s.size();) {
        size_t b = s.find(',', a);
        if (b == std::string::npos) b = s.size();
        if (b > a) out.push_back(s.substr(a, b - a));
        a = b + 1;
    }
    return out;
}

std::optional<Job> make(const CommentBook& book, const CarDef& def, const JobRandom& rnd, const JobTuning& t, const std::string& want) {
    Auto car(def);
    car.fill_stock(3);
    std::map<std::string, std::vector<int>> parts;  // service -> fitted stock parts
    for (const auto& f : car.fitted())
        if (const PartDef* d = def.part(f.id))
            if (std::string k = of(*d); !k.empty()) parts[k].push_back(f.id);
    if (parts.empty()) return std::nullopt;
    std::vector<std::string> chosen;
    if (!want.empty()) {
        if (!parts.count(want)) return std::nullopt;
        chosen.push_back(want);
    } else {
        auto roll = [&](const std::vector<std::string>& skip) {
            float total = 0;
            for (const auto& [k, ids] : parts) if (std::find(skip.begin(), skip.end(), k) == skip.end()) total += kWeight.at(k);
            if (total <= 0) return std::string();
            float r = rnd() * total;
            for (const auto& [k, ids] : parts) {
                if (std::find(skip.begin(), skip.end(), k) != skip.end()) continue;
                if ((r -= kWeight.at(k)) <= 0) return k;
            }
            return std::string();
        };
        chosen.push_back(roll({}));
        if (chosen[0].empty()) chosen[0] = parts.begin()->first;
        if (parts.size() > 1 && rnd() < 0.2f)  // "while it's here": a second service now and then
            if (std::string k2 = roll(chosen); !k2.empty()) chosen.push_back(k2);
    }
    std::sort(chosen.begin(), chosen.end(), [](const std::string& a, const std::string& b) {
        const auto& k = keys();
        return std::find(k.begin(), k.end(), a) < std::find(k.begin(), k.end(), b);
    });

    Job job;
    job.id = kRandomJobId;
    job.car_id = def.id;
    float cost = 0;
    int bolts = 0;
    std::vector<std::string> names;
    for (const auto& k : chosen)
        for (int id : parts[k]) {
            const PartDef* d = def.part(id);
            job.start.push_back({0, id, 0});  // worn out: it all comes off and new goes on
            cost += d->cost_max;
            bolts += int(d->bolts.size());
            names.push_back(d->name);
        }
    // the parts plus a little labor; it never pays like a repair job
    float fee = cost * 1.25f + 15.0f + 5.0f * float(names.size());
    // Enhanced pay (economy I2): the parts plus the labor for their bolts at your rank's rate; Owner mode pays less.
    if (t.pay) fee = econ::owner_pay(t.owner, cost + econ::labor(int(job.start.size()), bolts, t.skill) * kind_profile(def).labor[size_t(std::clamp(t.skill, 0, 4))]);
    job.fee = std::max(kMinFee, std::round(fee / 5.0f) * 5.0f);
    job.complete.push_back({1, 0, 3});
    job.anxiety = 0;

    std::string what;  // "an oil change and new wiper blades"
    for (size_t i = 0; i < chosen.size(); ++i) what += (i == 0 ? "" : i + 1 == chosen.size() ? " and " : ", ") + words(chosen[i]);
    std::string list;  // the parts by name, for the hints
    for (size_t i = 0; i < names.size(); ++i) list += (i == 0 ? "" : i + 1 == names.size() ? " and " : ", ") + names[i];
    static const char* asks[] = {"It's due for %s.", "I just need %s today.", "Can you squeeze in %s?", "Just %s, nothing fancy."};
    std::string request = asks[pick(4, rnd)];
    request.replace(request.find("%s"), 2, what);
    std::string hint = "New " + list + ".";

    std::vector<const CommentBook::Customer*> people;
    for (const auto& c : book.customers)
        if (!c.added || t.new_customers) people.push_back(&c);
    std::string thank = "Thanks. See you next time.";
    if (!people.empty()) {
        const CommentBook::Customer& who = *people[pick(people.size(), rnd)];
        auto lower = [](std::string f) { for (char& c : f) c = char(std::tolower(static_cast<unsigned char>(c))); return f; };
        job.images = {"jobs/random/" + lower(who.sad), "jobs/random/" + lower(who.happy)};
        if (!who.pre.empty() && rnd() < 0.5f) request = expand_comment(book, who.pre, {}, rnd) + " " + request;
        if (!who.thank.empty()) thank = expand_comment(book, who.thank, {}, rnd);
    }
    if (def.kind_id == "bike") { request = bike_words(request, rnd); thank = bike_words(thank, rnd); }
    job.phases.push_back({0, tidy_request(request), 0});
    std::string said = what + ", please.";  // what the talking customer asks for, after why
    said[0] = char(std::toupper(static_cast<unsigned char>(said[0])));
    job.phases.push_back({1, said, 0});
    job.phases.push_back({1, hint, 0});  // Job Help names the parts
    job.phases.push_back({2, thank, 1});
    std::string tag;
    for (const auto& k : chosen) tag += (tag.empty() ? "" : ",") + k;
    job.talk = nlohmann::json::object();
    job.talk["service"] = tag;
    return job;
}

}  // namespace gh::service
