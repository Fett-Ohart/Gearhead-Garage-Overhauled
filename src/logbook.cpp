#include "logbook.h"

#include <algorithm>
#include <map>

namespace gh::logbook {

namespace {

// Past owners, a line each, by the class groups of talk/vehicles.txt. Short, so two lines hold one.
struct Pool {
    const char* classes;  // space separated; "" = any vehicle
    std::vector<const char*> lines;
};

const std::vector<Pool>& pools() {
    static const std::vector<Pool> p = {
        {"", {"A schoolteacher who drove it to work and back, never faster than the limit.",
              "A traveling salesman who put more miles on it than anyone should.",
              "A young couple who took it on their honeymoon and kept it for the kids.",
              "A retired mailman who washed it every Sunday.",
              "A college kid who mostly forgot to change the oil.",
              "A widow who kept it in the garage and drove it to church.",
              "A night-shift nurse. It knew every road in the county after dark.",
              "A barber who parked it right in front of the shop.",
              "A farmer's son who learned to drive in it, mostly in the fields.",
              "An insurance agent who sold it after a raise.",
              "Somebody who left it behind a barn for years. Nobody knows why.",
              "A small-town dentist. The glovebox still has his business cards.",
              "A newspaper delivery man. The back seat smelled of ink for years.",
              "A band teacher who hauled a tuba in it every week.",
              "A pawnshop owner who took it as payment and never drove it."}},
        {"family", {"A family of five, plus a dog that chewed the seat belts.",
                    "A soccer mom who knew every field in three towns.",
                    "Grandparents who drove it to every birthday party in the family.",
                    "A dad who swore it would last forever. It nearly did.",
                    "A family that took it to the Grand Canyon one summer and never stopped talking about it."}},
        {"work cab", {"A plumber. The back still smells a little like it.",
                      "A roofing crew that hauled shingles in it every day.",
                      "A rancher who used it to pull stuck calves out of the mud.",
                      "A painter who left drips of eggshell white all over the bed.",
                      "A city fleet. It still has holes where the logo was bolted on.",
                      "A taxi company. It wore out three meters."}},
        {"muscle hotrod", {"A drag racer who ran it at the county strip every Friday night.",
                           "A greaser who kept a comb on the dash and a lot of tickets in the glovebox.",
                           "A teenager whose dad bought it new and regretted it.",
                           "A collector who never drove it in the rain. Or at all.",
                           "A gas station owner who raced it on the back roads after closing.",
                           "Someone who swapped the engine twice and the color three times."}},
        {"luxury", {"A country club member who traded it in every few years, but kept this one.",
                    "A banker who had it waxed every week.",
                    "A movie theater owner who parked it under the marquee.",
                    "A lawyer who drove it to the courthouse and nowhere else.",
                    "A chauffeur service. The back seat saw more of it than the front."}},
        {"race", {"A racing team that ran it for two seasons and sold it to pay the bills.",
                  "A privateer who slept in the trailer at every race.",
                  "A driving school. Many students. Many spins.",
                  "A museum that put it on show, then needed the floor space."}},
        {"police", {"The county sheriff's department. It chased a lot of speeders.",
                    "A small-town police force that mostly used it for parades."}},
        {"cruiser tourer standard sport dirt scooter", {
                    "A weekend rider who polished it more than rode it.",
                    "A long-distance rider who took it coast to coast twice.",
                    "A college student who rode it all through school, rain or shine.",
                    "A riding club regular. It has been to every rally in the state.",
                    "A pizza delivery driver who knew every shortcut in town.",
                    "A kid who learned to ride on it in a gravel lot."}},
        {"offroad", {"A hunting camp that used it to haul deer out of the woods.",
                     "A park ranger who patrolled the trails in it.",
                     "Weekend mudders who never once washed it.",
                     "A farm that used it to check the fences."}},
        {"camper", {"Retirees who drove it to every national park they could find.",
                    "A family that took it to the lake every summer.",
                    "A touring band that lived in it for three years."}},
        {"rig", {"An owner-operator who put a million miles on it.",
                 "A freight company that ran it day and night.",
                 "A long-haul driver who knew every truck stop by name."}},
    };
    return p;
}

bool in_list(const char* list, const std::string& word) {
    if (word.empty()) return false;
    std::string s = std::string(" ") + list + " ";
    return s.find(" " + word + " ") != std::string::npos;
}

uint32_t next(uint32_t& s) {  // xorshift
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

std::string names_list(const std::vector<std::string>& names) {
    std::string out;
    const size_t shown = names.size() > 3 ? 2 : names.size();
    for (size_t i = 0; i < shown; ++i) {
        if (i > 0) out += (i + 1 == shown && shown == names.size()) ? " and " : ", ";
        out += names[i];
    }
    if (shown < names.size()) out += " and " + std::to_string(names.size() - shown) + " more";
    return out;
}

const char* finish_name(int f) {
    static const char* n[5] = {"", "metallic", "pearl", "matte", "metalflake"};
    return f >= 1 && f <= 4 ? n[f] : "";
}

std::string part_name(const Namer& names, int car_id, int id) {
    std::string n = names.part ? names.part(car_id, id) : std::string();
    return n.empty() ? std::string("a part") : n;
}

}  // namespace

std::vector<std::string> past_owners(const std::string& cls, int year, int now_year, uint32_t seed) {
    std::vector<std::string> out;
    uint32_t s = seed * 2654435761u + 0x9e3779b9u;
    if (s == 0) s = 1;
    next(s);
    if (cls == "holiday") {
        out.push_back("One careful owner at the North Pole. Flown mostly at night, once a year.");
        return out;
    }
    const int age = year > 0 ? std::max(0, now_year - year) : -1;
    int n = age < 0 ? 1 + int(next(s) % 2) : age < 4 ? 1 : age < 15 ? 2 : kMaxOwners;
    if (age >= 15 && next(s) % 4 == 0) --n;  // some keep a car a long time
    const Pool* own = nullptr;
    for (const auto& p : pools()) if (*p.classes && in_list(p.classes, cls)) own = &p;
    const Pool& any = pools().front();
    std::vector<const char*> used;
    // year spans: cut points between the model year and now
    std::vector<int> cuts;
    if (age > 0) {
        for (int i = 1; i < n; ++i) cuts.push_back(year + int(next(s) % uint32_t(std::max(1, age))));
        std::sort(cuts.begin(), cuts.end());
    }
    for (int i = 0; i < n; ++i) {
        const Pool& pool = (own && next(s) % 5 < 3) ? *own : any;
        const char* line = pool.lines[next(s) % pool.lines.size()];
        for (int tries = 0; tries < 8 && std::find(used.begin(), used.end(), line) != used.end(); ++tries)
            line = any.lines[next(s) % any.lines.size()];
        used.push_back(line);
        std::string t;
        if (age > 0) {
            const int from = i == 0 ? year : cuts[size_t(i - 1)];
            const int to = i + 1 == n ? now_year : cuts[size_t(i)];
            t = from == to ? std::to_string(from) + ": " : std::to_string(from) + " to " + std::to_string(to) + ": ";
        } else if (age == 0) {
            t = std::to_string(now_year) + ": ";
        }
        out.push_back(t + line);
    }
    return out;
}

void add(OwnedCar& c, int day, const std::string& kind, const std::string& text) {
    c.log.push_back({std::max(0, day), kind, text});
    while (c.log.size() > kMaxEntries) {  // the oldest of your own entries go; past owners stay
        auto it = std::find_if(c.log.begin(), c.log.end(), [](const LogEntry& e) { return e.kind != "owner"; });
        if (it == c.log.end()) break;
        c.log.erase(it);
    }
}

void start(OwnedCar& c, int day, const std::vector<std::string>& owners, const std::string& how) {
    c.log.clear();
    for (const auto& o : owners) c.log.push_back({0, "owner", o});
    if (!how.empty()) add(c, day, "bought", how);
    c.log_snap = snap_of(c);
}

LogSnap snap_of(const OwnedCar& c) {
    LogSnap s;
    s.set = true;
    for (const auto& p : c.parts) s.parts.push_back({p.id, p.condition, p.size, p.wide ? 1 : 0});
    std::sort(s.parts.begin(), s.parts.end());
    s.paint = c.paint;
    s.paint2 = c.paint2;
    s.finish = c.finish;
    s.worn = c.worn;
    s.frame = c.frame;
    s.dyno_best = c.dyno_best;
    s.style = c.style;
    return s;
}

std::vector<LogEntry> changes(const OwnedCar& c, int day, const Namer& names) {
    std::vector<LogEntry> out;
    if (!c.log_snap.set) return out;
    const LogSnap& was = c.log_snap;
    const LogSnap now = snap_of(c);
    // parts, matched by id (a car has one of each); several of one id pair up in order
    std::map<int, std::vector<std::array<int, 4>>> a, b;
    for (const auto& p : was.parts) a[p[0]].push_back(p);
    for (const auto& p : now.parts) b[p[0]].push_back(p);
    std::vector<std::string> fitted, renewed, off;
    bool tires = false;
    for (const auto& [id, list] : b) {
        const auto it = a.find(id);
        const size_t had = it == a.end() ? 0 : it->second.size();
        for (size_t k = 0; k < list.size(); ++k) {
            if (k >= had) { fitted.push_back(part_name(names, c.car_id, id)); continue; }
            const auto& o = it->second[k];
            if (list[k][1] > o[1]) renewed.push_back(part_name(names, c.car_id, id));
            if (list[k][2] != o[2] || list[k][3] != o[3]) tires = true;
        }
    }
    for (const auto& [id, list] : a) {
        const auto it = b.find(id);
        const size_t has = it == b.end() ? 0 : it->second.size();
        for (size_t k = has; k < list.size(); ++k) off.push_back(part_name(names, c.car_id, id));
    }
    std::string work;
    auto sentence = [&](const std::string& t) { work += (work.empty() ? "" : " ") + t; };
    if (!fitted.empty()) sentence("New: " + names_list(fitted) + ".");
    if (!renewed.empty()) sentence("Renewed: " + names_list(renewed) + ".");
    if (!off.empty()) sentence("Taken off: " + names_list(off) + ".");
    if (tires) sentence("New tire size.");
    if (!work.empty()) out.push_back({day, "work", work});
    // paint: a new color, finish or style, or a fresh coat over tired paint
    const bool color = now.paint != was.paint || now.paint2 != was.paint2 || now.finish != was.finish || now.style != was.style;
    if (color || now.worn < was.worn) {
        std::string name = names.paint ? names.paint(now.paint) : std::string();
        std::string t = "Painted";
        if (!name.empty()) t += " " + name;
        if (*finish_name(now.finish)) t += std::string(" ") + finish_name(now.finish);
        if (!now.style.empty() && now.style != was.style) t += ", " + now.style;
        out.push_back({day, "paint", t + "."});
    }
    if (now.frame != was.frame && now.frame >= 0) {
        const std::string name = names.paint ? names.paint(now.frame) : std::string();
        out.push_back({day, "paint", name.empty() ? std::string("Frame powder-coated.") : "Frame powder-coated " + name + "."});
    }
    if (now.dyno_best > was.dyno_best)
        out.push_back({day, "dyno", "Dyno best: " + std::to_string(now.dyno_best) + " hp."});
    return out;
}

bool pending(const OwnedCar& c) {
    if (!c.log_snap.set) return false;
    const LogSnap now = snap_of(c);
    const LogSnap& was = c.log_snap;
    // a part only wearing down is not news
    bool parts = now.parts.size() != was.parts.size();
    for (size_t i = 0; !parts && i < now.parts.size(); ++i)
        parts = now.parts[i][0] != was.parts[i][0] || now.parts[i][1] > was.parts[i][1] || now.parts[i][2] != was.parts[i][2] ||
                now.parts[i][3] != was.parts[i][3];
    return parts || now.paint != was.paint || now.paint2 != was.paint2 || now.finish != was.finish || now.style != was.style ||
           now.worn < was.worn || (now.frame != was.frame && now.frame >= 0) || now.dyno_best > was.dyno_best;
}

int sync(OwnedCar& c, int day, const Namer& names) {
    if (!c.log_snap.set) {
        c.log_snap = snap_of(c);
        return 0;
    }
    const auto ch = changes(c, day, names);
    for (const auto& e : ch) add(c, e.day, e.kind, e.text);
    c.log_snap = snap_of(c);  // also takes in parts wearing down, so they are not news later
    return int(ch.size());
}

int own_work(const OwnedCar& c) {
    int n = 0;
    for (const auto& e : c.log) n += e.kind == "work" || e.kind == "paint" || e.kind == "dyno";
    return n + (pending(c) ? 1 : 0);
}

int past_owner_count(const OwnedCar& c) {
    int n = 0;
    for (const auto& e : c.log) n += e.kind == "owner";
    return n;
}

float resale_factor(const OwnedCar& c) { return 1.0f + kBonusPerEntry * float(std::min(own_work(c), kFullEntries)); }

bool full(const OwnedCar& c) { return own_work(c) >= kFullEntries; }

std::string when(const LogEntry& e) { return e.kind == "owner" || e.day <= 0 ? std::string("Before you") : "Day " + std::to_string(e.day); }

std::string summary(const OwnedCar& c) {
    const int owners = past_owner_count(c);
    const int entries = int(c.log.size()) - owners;
    std::string t = "Logbook: ";
    if (owners > 0) t += std::to_string(owners) + (owners == 1 ? " owner" : " owners") + " before you, ";
    t += std::to_string(entries) + (entries == 1 ? " entry" : " entries");
    if (full(c)) t += " (full)";
    return t;
}

std::vector<std::string> card_lines(const OwnedCar& c, int n) {
    std::vector<std::string> out;
    if (c.log.empty()) return out;
    out.push_back(summary(c));
    int shown = 0;
    for (auto it = c.log.rbegin(); it != c.log.rend() && shown < n; ++it, ++shown) {
        if (it->kind == "owner") break;
        out.push_back(when(*it) + ": " + it->text);
    }
    return out;
}

std::vector<LogEntry> rows(const OwnedCar& c) {
    std::vector<LogEntry> out;
    for (auto it = c.log.rbegin(); it != c.log.rend(); ++it)
        if (it->kind != "owner") out.push_back(*it);
    for (auto it = c.log.rbegin(); it != c.log.rend(); ++it)
        if (it->kind == "owner") out.push_back(*it);
    return out;
}

}  // namespace gh::logbook
