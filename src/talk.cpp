#include <cstdlib>
#include <cstdio>
#include "talk.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <ctime>
#include <sstream>

#include "career.h"
#include "cardef.h"
#include "jobgen.h"

namespace gh::talk {

namespace {

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}
std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) { if (!trim(cur).empty()) out.push_back(trim(cur)); cur.clear(); }
        else cur += c;
    }
    if (!trim(cur).empty()) out.push_back(trim(cur));
    return out;
}
uint32_t fnv(const std::string& s) {
    uint32_t h = 2166136261u;
    for (unsigned char c : s) { h ^= c; h *= 16777619u; }
    return h ? h : 1;
}
size_t pick(size_t n, const Rng& rnd) { return n ? std::min(n - 1, size_t(rnd() * float(n))) : 0; }
template <class T> const T& pick_of(const std::vector<T>& v, const Rng& rnd) { return v[pick(v.size(), rnd)]; }
bool contains(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
std::string money(float f) {
    char b[32];
    std::snprintf(b, sizeof b, "%.0f", double(std::round(f)));
    std::string s = b, out;
    int n = 0;
    for (size_t i = s.size(); i-- > 0;) {
        out.insert(out.begin(), s[i]);
        if (++n % 3 == 0 && i > 0 && std::isdigit(static_cast<unsigned char>(s[i - 1]))) out.insert(out.begin(), ',');
    }
    return out;
}

const std::vector<std::string> kKeys = {"mood", "age", "sex", "role", "not_role", "kind", "vehicle", "era", "class", "model", "not_model", "twist",
                                        "season", "month", "holiday",
                                        "time", "weather", "result", "event", "then", "back", "notice", "was", "region"};
const std::vector<std::string> kCats = {
    "greet", "back", "story", "close", "follow", "refer", "refer_bad", "thank", "notice", "extra_decal", "extra_paint",
    "extra_upgrade", "extra_remove", "extra_rusty", "extra_wheels", "extra_perf", "extra_deadline", "rush", "smug_paint",
    "angry_deadline", "haggle_ask", "haggle_yes", "haggle_firm", "haggle_walk", "call", "call_pay", "mystery", "mystery_hint1",
    "mystery_hint2", "bad_short", "bad_check", "payback", "find_ask", "find_done", "find_expired", "holiday", "legend",
    "legend_thank", "grownup", "tip", "extra_hp", "extra_handling", "twist", "pile_ask", "pile_sold", "pile_kept", "trade_ask", "trade_ask_goods", "trade_took", "trade_cash", "haggle_trade", "haggle_trade_goods", "pile_swap",
    "pile_swap_goods", "pile_swap_took", "chassis_ask", "chassis_took", "service", "twin",
    "diag_symptom", "diag_where", "diag_hint1", "diag_hint2", "diag_hint3", "diag_listen", "diag_spot_on", "diag_ok", "diag_fumble",
    "diag_tell", "diag_cold", "diag_last_shop", "diag_guess", "diag_comeback", "diag_comeback_done", "diag_root"};
const std::vector<std::string> kJobSlots = {"twin", "lastcar", "mycar", "referrer", "part", "minutes", "fee", "offer", "price", "pay", "decal",
                                            "color", "wish", "upgrade", "rims", "tires", "hp", "handling", "where"};

}  // namespace

std::vector<std::string> slots_in(const std::string& text);

const char* age_name(Age a) {
    switch (a) {
        case Age::teen: return "teen";
        case Age::young: return "young";
        case Age::adult: return "adult";
        case Age::senior: return "senior";
    }
    return "adult";
}
std::optional<Age> age_from(const std::string& s) {
    const std::string l = lower(s);
    if (l == "teen") return Age::teen;
    if (l == "young") return Age::young;
    if (l == "adult" || l == "middle") return Age::adult;
    if (l == "senior" || l == "old") return Age::senior;
    return std::nullopt;
}

const std::vector<std::string>& moods() {
    static const std::vector<std::string> m = {"neutral", "happy", "angry", "worried", "embarrassed", "excited", "sad", "crying", "smug",
                                               "panicked", "shocked", "shifty", "tears", "starstruck", "exhausted", "unimpressed"};
    return m;
}
bool positive_mood(const std::string& m) {
    return m == "happy" || m == "excited" || m == "smug" || m == "tears" || m == "starstruck";
}

std::string mood_words(const std::string& m) {
    if (m == "tears") return "in happy tears";
    if (m == "crying") return "in tears";
    if (m == "exhausted") return "worn out";
    if (m == "panicked") return "in a panic";
    return m.empty() ? std::string("happy") : m;
}

bool Person::has_role(const std::string& r) const { return contains(roles, r); }
bool Person::fits_vehicle(const std::string& v) const { return vehicles.empty() || contains(vehicles, v); }

const std::vector<Line>& Library::lines(const std::string& cat) const {
    static const std::vector<Line> none;
    auto it = cats.find(cat);
    return it == cats.end() ? none : it->second;
}
const Person* Library::person(const std::string& id) const {
    for (const auto& p : cast) if (p.id == id) return &p;
    return nullptr;
}
size_t Library::size() const {
    size_t n = 0;
    for (const auto& [k, v] : cats) n += v.size();
    return n;
}

bool parse_library(const std::string& text, const std::string& file, Library& lib, std::string& error) {
    std::istringstream in(text);
    std::string raw, cat;
    std::map<std::string, std::vector<std::string>> filter;
    std::string then, pool;
    int n = 0;
    while (std::getline(in, raw)) {
        ++n;
        std::string line = trim(raw);
        if (line.empty() || line[0] == ';') continue;
        if (line[0] == '@') {
            std::istringstream h(line.substr(1));
            std::string word;
            h >> word;
            cat.clear();
            pool.clear();
            filter.clear();
            then.clear();
            if (word == "pool") {
                h >> pool;
                if (pool.empty()) { error = file + ":" + std::to_string(n) + ": @pool needs a name"; return false; }
                continue;
            }
            if (!contains(kCats, word)) { error = file + ":" + std::to_string(n) + ": unknown category '" + word + "'"; return false; }
            cat = word;
            while (h >> word) {
                size_t eq = word.find('=');
                if (eq == std::string::npos) { error = file + ":" + std::to_string(n) + ": filter without '=': " + word; return false; }
                std::string key = word.substr(0, eq);
                if (!contains(kKeys, key)) { error = file + ":" + std::to_string(n) + ": unknown filter '" + key + "'"; return false; }
                if (key == "then") then = word.substr(eq + 1);
                else filter[key] = split(word.substr(eq + 1), ',');
            }
            continue;
        }
        if (!pool.empty()) { lib.pools[pool].push_back(line); continue; }
        if (cat.empty()) { error = file + ":" + std::to_string(n) + ": line before any @section"; return false; }
        Line l;
        l.then = then;
        if (size_t tp = line.rfind(" then="); tp != std::string::npos && line.find(' ', tp + 1) == std::string::npos) {
            l.then = line.substr(tp + 6);  // a line's own follow-up: "... then=teen:joyride"
            line = trim(line.substr(0, tp));
        }
        l.text = line;
        l.filter = filter;
        l.file = file;
        l.line_no = n;
        l.id = fnv(cat + "|" + line);
        for (const auto& sl : slots_in(line)) if (contains(kJobSlots, sl) && !contains(l.needs, sl)) l.needs.push_back(sl);
        lib.cats[cat].push_back(std::move(l));
    }
    return true;
}

bool parse_cast(const std::string& text, Library& lib, std::string& error) {
    std::istringstream in(text);
    std::string raw;
    int n = 0;
    while (std::getline(in, raw)) {
        ++n;
        std::string line = trim(raw);
        if (line.empty() || line[0] == ';') continue;
        std::vector<std::string> cols;
        std::string cur;
        for (char c : line) { if (c == '|') { cols.push_back(trim(cur)); cur.clear(); } else cur += c; }
        cols.push_back(trim(cur));
        if (cols.size() < 4) { error = "cast.txt:" + std::to_string(n) + ": needs id | age | sex | roles"; return false; }
        auto age = age_from(cols[1]);
        if (!age) { error = "cast.txt:" + std::to_string(n) + ": unknown age " + cols[1]; return false; }
        Person* p = nullptr;
        for (auto& q : lib.cast) if (q.id == cols[0]) p = &q;
        if (!p) continue;  // not in this pack
        p->age = *age;
        p->sex = cols[2].empty() ? 'x' : cols[2][0];
        p->roles = split(cols[3], ' ');
        if (cols.size() > 4) p->call = cols[4];
        if (cols.size() > 5) p->fav_color = cols[5];
        if (cols.size() > 6) p->vehicles = split(cols[6], ' ');
        if (cols.size() > 7 && !cols[7].empty()) p->kind = cols[7];
    }
    return true;
}

void merge_people(const nlohmann::json& doc, const AssetPack& pack, Library& lib) {
    const nlohmann::json* list = &doc;
    if (doc.is_object() && doc.contains("people")) list = &doc["people"];
    if (!list->is_array()) return;
    for (const auto& e : *list) {
        if (!e.is_object() || !e.contains("id") || !e["id"].is_string()) continue;
        const std::string id = e["id"].get<std::string>();
        const std::string dir = "faces/people/" + id;
        const bool pics = pack.exists(dir + "/neutral.jpg") || pack.exists(dir + "/happy.jpg");
        Person* p = nullptr;
        for (auto& q : lib.cast) if (q.id == id) p = &q;
        if (!p && !pics) continue;  // nobody can see them yet
        if (!p) { lib.cast.emplace_back(); p = &lib.cast.back(); p->id = id; }
        if (pics) p->portraits = dir;
        if (e.contains("name") && e["name"].is_string()) p->name = e["name"].get<std::string>();
        if (e.contains("call") && e["call"].is_string()) p->call = e["call"].get<std::string>();
        if (e.contains("age") && e["age"].is_string())
            if (auto a = age_from(e["age"].get<std::string>())) p->age = *a;
        if (e.contains("sex") && e["sex"].is_string() && !e["sex"].get<std::string>().empty()) p->sex = e["sex"].get<std::string>()[0];
        auto strings = [&](const char* k, std::vector<std::string>& out) {
            if (!e.contains(k) || !e[k].is_array()) return;
            out.clear();
            for (const auto& s : e[k]) if (s.is_string()) out.push_back(s.get<std::string>());
        };
        std::vector<std::string> roles;  // roles add to the ones cast.txt gave (shady, student...), never replace them
        strings("roles", roles);
        for (const auto& r : roles) if (!contains(p->roles, r)) p->roles.push_back(r);
        strings("vehicles", p->vehicles);
        if (e.contains("kind") && e["kind"].is_string()) p->kind = e["kind"].get<std::string>();
        if (e.contains("fav_color") && e["fav_color"].is_string()) p->fav_color = e["fav_color"].get<std::string>();
        if (e.contains("twin") && e["twin"].is_string()) p->twin = e["twin"].get<std::string>();
    }
    // A role named after another person ("cop" on cop_2, "burgle" on burgle_3) brings that person's roles along,
    // so variants say the same role lines as the face they're a version of.
    for (auto& q : lib.cast) {
        std::vector<std::string> add;
        for (const auto& r : q.roles)
            if (r != q.id)
                for (const auto& o : lib.cast)
                    if (o.id == r) for (const auto& x : o.roles) if (!contains(q.roles, x) && !contains(add, x)) add.push_back(x);
        q.roles.insert(q.roles.end(), add.begin(), add.end());
    }
}

bool load_library(const AssetPack& pack, const CommentBook& book, Library& lib, std::string& error) {
    lib = Library{};
    for (const auto& c : book.customers) {  // the old random customers, by picture
        Person p;
        std::string f = lower(c.happy);
        size_t dash = f.rfind("-h.");
        p.id = dash == std::string::npos ? f : f.substr(0, dash);
        p.happy = "jobs/random/" + f;
        p.sad = "jobs/random/" + lower(c.sad);
        p.pre = c.pre;
        p.post = c.post;
        p.thank = c.thank;
        if (std::none_of(lib.cast.begin(), lib.cast.end(), [&](const Person& q) { return q.id == p.id; })) lib.cast.push_back(p);
    }
    if (auto bytes = pack.read_bytes("talk/cast.txt"))
        if (!parse_cast(std::string(bytes->begin(), bytes->end()), lib, error)) return false;
    if (auto bytes = pack.read_bytes("people/people.json")) {
        try {
            merge_people(nlohmann::json::parse(bytes->begin(), bytes->end()), pack, lib);
        } catch (const std::exception&) {
        }
    }
    bool any = false;
    for (const auto& f : pack.list("talk")) {
        if (f.size() < 4 || f.substr(f.size() - 4) != ".txt" || f == "cast.txt") continue;
        if (f == "vehicles.txt") {
            if (auto bytes = pack.read_bytes("talk/" + f))
                if (!parse_vehicles(std::string(bytes->begin(), bytes->end()), lib, error)) return false;
            continue;
        }
        auto bytes = pack.read_bytes("talk/" + f);
        if (!bytes) continue;
        if (!parse_library(std::string(bytes->begin(), bytes->end()), "talk/" + f, lib, error)) return false;
        any = true;
    }
    for (auto& p : lib.cast) if (p.call.empty()) p.call = p.name;
    return any && !lib.cast.empty();
}

// ---- State ----

nlohmann::json State::to_json() const {
    nlohmann::json o;
    o["n"] = counter;
    o["recent"] = std::vector<uint32_t>(recent.begin(), recent.end());
    for (const auto& [k, v] : said) o["said"][k] = v;
    for (const auto& [k, l] : people)
        o["people"][k] = {{"jobs", l.jobs}, {"first", l.first}, {"last", l.last}, {"car", l.last_car}, {"moods", l.moods},
                          {"grown", l.grown}, {"happy", l.happy}, {"unhappy", l.unhappy}};
    o["deck"] = deck;
    for (const auto& p : pending)
        o["pending"].push_back({{"event", p.event}, {"person", p.person}, {"car", p.car}, {"due", p.due}, {"until", p.until}, {"money", p.money}});
    if (wanted.active())
        o["wanted"] = {{"car", wanted.car_id}, {"person", wanted.person}, {"name", wanted.car}, {"max", wanted.max_price},
                       {"fee", wanted.fee}, {"until", wanted.until}};
    o["holidays"] = std::vector<std::string>(holidays_done.begin(), holidays_done.end());
    if (again.is_object()) o["again"] = again;
    o["legend"] = legend_done;
    o["gaps"] = {last_call, last_haggle, last_bad, last_find, last_mystery};
    o["last_pile"] = last_pile;
    o["last_chassis"] = last_chassis;
    return o;
}

State State::from_json(const nlohmann::json& o) {
    State s;
    if (!o.is_object()) return s;
    try {
        s.counter = o.value("n", 0);
        if (o.contains("recent")) for (const auto& v : o["recent"]) s.recent.push_back(v.get<uint32_t>());
        if (o.contains("said") && o["said"].is_object())
            for (auto it = o["said"].begin(); it != o["said"].end(); ++it) s.said[it.key()] = it.value().get<std::vector<uint32_t>>();
        if (o.contains("people") && o["people"].is_object())
            for (auto it = o["people"].begin(); it != o["people"].end(); ++it) {
                const auto& v = it.value();
                PersonLog l;
                l.jobs = v.value("jobs", 0);
                l.first = v.value("first", 0);
                l.last = v.value("last", 0);
                l.last_car = v.value("car", std::string());
                if (v.contains("moods")) l.moods = v["moods"].get<std::vector<std::string>>();
                l.grown = v.value("grown", false);
                l.happy = v.value("happy", 0);
                l.unhappy = v.value("unhappy", 0);
                s.people[it.key()] = l;
            }
        if (o.contains("deck")) s.deck = o["deck"].get<std::vector<std::string>>();
        if (o.contains("pending"))
            for (const auto& v : o["pending"])
                s.pending.push_back({v.value("event", std::string()), v.value("person", std::string()), v.value("car", std::string()),
                                     v.value("due", 0), v.value("until", 0), v.value("money", 0.0f)});
        if (o.contains("wanted") && o["wanted"].is_object()) {
            const auto& w = o["wanted"];
            s.wanted.car_id = w.value("car", -1);
            s.wanted.person = w.value("person", std::string());
            s.wanted.car = w.value("name", std::string());
            s.wanted.max_price = w.value("max", 0.0f);
            s.wanted.fee = w.value("fee", 0.0f);
            s.wanted.until = w.value("until", 0);
        }
        if (o.contains("holidays")) for (const auto& v : o["holidays"]) s.holidays_done.insert(v.get<std::string>());
        if (o.contains("again") && o["again"].is_object()) s.again = o["again"];
        s.legend_done = o.value("legend", false);
        s.last_pile = o.value("last_pile", -100);
        s.last_chassis = o.value("last_chassis", -100);
        if (o.contains("gaps") && o["gaps"].size() == 5) {
            s.last_call = o["gaps"][0]; s.last_haggle = o["gaps"][1]; s.last_bad = o["gaps"][2];
            s.last_find = o["gaps"][3]; s.last_mystery = o["gaps"][4];
        }
    } catch (const std::exception&) {
        return State{};
    }
    return s;
}

// ---- When ----

std::string When::season() const {
    if (month == 12 || month <= 2) return "winter";
    if (month <= 5) return "spring";
    if (month <= 8) return "summer";
    return "fall";
}
namespace {
int day_of_year(int y, int m, int d) {
    static const int before[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    return before[std::clamp(m, 1, 12) - 1] + d + (leap && m > 2 ? 1 : 0);
}
int weekday(int y, int m, int d) {  // 0 = Sunday (Sakamoto)
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[std::clamp(m, 1, 12) - 1] + d) % 7;
}
int nth_sunday(int y, int m, int n) {  // day of the month
    const int first = 1 + (7 - weekday(y, m, 1)) % 7;
    return first + 7 * (n - 1);
}
}  // namespace

int easter_day_of_year(int y) {  // Western Easter Sunday (anonymous Gregorian computus)
    const int a = y % 19, b = y / 100, c = y % 100, d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
    const int h = (19 * a + b - d - g + 15) % 30, i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7;
    const int m = (a + 11 * h + 22 * l) / 451, month = (h + l - 7 * m + 114) / 31, day = (h + l - 7 * m + 114) % 31 + 1;
    return day_of_year(y, month, day);
}

std::string When::holiday() const {
    if (holiday_mode() == HolidayMode::off) return "";
    const int doy = day_of_year(year, month, day);
    const int easter = easter_day_of_year(year);
    if (month == 2 && day <= 2) return "groundhog";
    if (month == 2 && day >= 7 && day <= 14) return "valentine";
    if (month == 3 && day >= 14 && day <= 17) return "stpatrick";
    if (doy >= easter - 6 && doy <= easter + 1) return "easter";
    if (month == 5 && day >= nth_sunday(year, 5, 2) - 6 && day <= nth_sunday(year, 5, 2)) return "mothersday";
    if (month == 6 && day >= nth_sunday(year, 6, 3) - 6 && day <= nth_sunday(year, 6, 3)) return "fathersday";
    if ((month == 6 && day >= 28) || (month == 7 && day <= 4)) return "july4";
    if (month == 10 && day >= 20) return "halloween";
    if (month == 11 && day >= 20 && day <= 28) return "thanksgiving";
    if (month == 12 && day >= 10 && day <= 26) return "christmas";
    if ((month == 12 && day >= 29) || (month == 1 && day <= 2)) return "newyear";
    return "";
}

namespace {
HolidayMode g_holiday_mode = HolidayMode::full;
}
void set_holiday_mode(HolidayMode m) { g_holiday_mode = m; }
HolidayMode holiday_mode() { return g_holiday_mode; }
std::string When::time() const {
    if (hour >= 5 && hour < 12) return "morning";
    if (hour >= 12 && hour < 17) return "afternoon";
    if (hour >= 17 && hour < 22) return "evening";
    return "night";
}
std::string When::weather_for(int year, int month, int day) {
    const uint32_t h = fnv(std::to_string(year) + "-" + std::to_string(month) + "-" + std::to_string(day));
    const float r = float(h % 1000) / 1000.0f;
    When w;
    w.month = month;
    const std::string s = w.season();
    if (s == "winter") return r < 0.3f ? "snow" : r < 0.55f ? "cold" : r < 0.7f ? "rain" : "clear";
    if (s == "summer") return r < 0.4f ? "hot" : r < 0.55f ? "rain" : "clear";
    if (s == "spring") return r < 0.35f ? "rain" : "clear";
    return r < 0.3f ? "rain" : r < 0.45f ? "cold" : "clear";
}
When When::now() {
    When w;
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    w.year = tm.tm_year + 1900;
    w.month = tm.tm_mon + 1;
    w.day = tm.tm_mday;
    w.hour = tm.tm_hour;
    w.weather = weather_for(w.year, w.month, w.day);
    return w;
}

// ---- Slots ----

const std::map<std::string, std::vector<Age>>& slot_ages() {
    static const std::vector<Age> all = {Age::teen, Age::young, Age::adult, Age::senior};
    static const std::map<std::string, std::vector<Age>> m = {
        {"car", all}, {"vehicle", all}, {"vehicles", all}, {"part", all}, {"minutes", all}, {"fee", all}, {"offer", all},
        {"price", all}, {"fits", all}, {"mine", all}, {"pay", all}, {"decal", all}, {"color", all}, {"fav", all}, {"thing", all}, {"lastcar", all}, {"mycar", all},
        {"player", all}, {"referrer", all}, {"wish", all}, {"upgrade", all}, {"rims", all}, {"tires", all}, {"hp", all},
        {"handling", all}, {"where", all}, {"sibling", all}, {"friend", all}, {"pet", all}, {"twin", all},
        {"kid", {Age::adult}},
        {"grandkid", {Age::senior}},
        {"parent", {Age::teen, Age::young}},
        {"parents", {Age::teen, Age::young}},
        {"spouse", {Age::young, Age::adult, Age::senior}},
        {"boss", {Age::young, Age::adult}},
        {"workplace", {Age::young, Age::adult}},
        {"school", {Age::teen}},
        {"coach", {Age::teen}},
        {"oldfriend", {Age::senior}},
    };
    return m;
}

namespace {

std::string family_word(const std::string& slot, const Ctx& c, const Library& lib, const Rng& rnd) {
    auto from = [&](const std::string& pool, std::vector<std::string> dflt) {
        auto it = lib.pools.find(pool);
        const auto& v = it != lib.pools.end() && !it->second.empty() ? it->second : dflt;
        return v.empty() ? std::string() : v[pick(v.size(), rnd)];
    };
    if (slot == "kid") return from("kid", {"kid", "son", "daughter"});
    if (slot == "grandkid") return from("grandkid", {"grandson", "granddaughter"});
    if (slot == "parent") return from("parent", {"dad", "mom"});
    if (slot == "parents") return from("parents", {"parents", "folks"});
    if (slot == "spouse") return from("spouse", {"wife", "husband"});
    if (slot == "sibling") return from("sibling", {"brother", "sister", "cousin"});
    if (slot == "boss") return from("boss", {"boss"});
    if (slot == "friend") return from("fname", {"Earl"});
    (void)c;
    return {};
}

std::string slot_value(const Library& lib, const std::string& name, const Ctx& c, std::map<std::string, std::string>& cache, const Rng& rnd) {
    if (auto it = c.slots.find(name); it != c.slots.end()) return it->second;
    if (auto it = cache.find(name); it != cache.end()) return it->second;
    std::string v;
    if (name == "car") v = c.car.empty() ? c.noun : c.car;
    else if (name == "vehicle") v = c.noun;
    else if (name == "vehicles") v = c.noun == "quad" ? "quads" : c.noun + "s";
    else if (name == "fav") v = c.person && !c.person->fav_color.empty() ? c.person->fav_color : "Royal Blue";
    else if (name == "player") v = "pal";
    else {
        v = family_word(name, c, lib, rnd);
        if (v.empty()) {
            auto it = lib.pools.find(name);
            if (it != lib.pools.end() && !it->second.empty()) v = it->second[pick(it->second.size(), rnd)];
        }
    }
    if (v.empty()) return "{" + name + "}";
    cache[name] = v;
    return v;
}

// {a|b|c} choices and {slot} names, inner first. Choices may hold slots ("{my {kid}|the kid}").
std::string expand(const Library& lib, const std::string& text, const Ctx& c, std::map<std::string, std::string>& cache, const Rng& rnd,
                   int depth = 0) {
    std::string out;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '{') { out += text[i]; continue; }
        int level = 1;
        size_t j = i + 1;
        for (; j < text.size() && level > 0; ++j) {
            if (text[j] == '{') ++level;
            else if (text[j] == '}') --level;
        }
        if (level != 0) { out += text.substr(i); break; }
        std::string inner = text.substr(i + 1, j - i - 2);
        // top-level alternatives
        std::vector<std::string> alts;
        std::string cur;
        int lv = 0;
        for (char ch : inner) {
            if (ch == '{') ++lv;
            if (ch == '}') --lv;
            if (ch == '|' && lv == 0) { alts.push_back(cur); cur.clear(); }
            else cur += ch;
        }
        alts.push_back(cur);
        if (alts.size() > 1) {
            out += depth < 4 ? expand(lib, alts[pick(alts.size(), rnd)], c, cache, rnd, depth + 1) : alts[0];
        } else {
            const bool cap = !inner.empty() && std::isupper(static_cast<unsigned char>(inner[0]));
            std::string v = slot_value(lib, lower(inner), c, cache, rnd);
            if (v.size() > 1 && v[0] == '{') v = "{" + inner + "}";
            else if (cap && !v.empty()) v[0] = char(std::toupper(static_cast<unsigned char>(v[0])));
            out += v;
        }
        i = j - 1;
    }
    return out;
}

void fix_articles(std::string& s) {
    auto vowel = [](char ch) { ch = char(std::tolower(static_cast<unsigned char>(ch))); return ch == 'a' || ch == 'e' || ch == 'i' || ch == 'o' || ch == 'u'; };
    for (size_t p = 0; p + 2 < s.size(); ++p) {
        const bool start = p == 0 || s[p - 1] == ' ' || s[p - 1] == '"';
        if (!start || (s[p] != 'a' && s[p] != 'A') || s[p + 1] != ' ') continue;
        char n = s[p + 2];
        bool want_an = vowel(n);
        if (s.compare(p + 2, 3, "one") == 0 || s.compare(p + 2, 3, "uni") == 0 || s.compare(p + 2, 3, "use") == 0 ||
            s.compare(p + 2, 2, "Eu") == 0)
            want_an = false;
        if (s.compare(p + 2, 3, "F-3") == 0 || s.compare(p + 2, 4, "hour") == 0) want_an = true;
        if (want_an) s.insert(p + 1, "n");
    }
}

void capitals(std::string& s) {
    bool cap = true;
    for (size_t i = 0; i < s.size(); ++i) {
        char& ch = s[i];
        if (cap && std::isalpha(static_cast<unsigned char>(ch))) { ch = char(std::toupper(static_cast<unsigned char>(ch))); cap = false; }
        else if (ch == '.' || ch == '!' || ch == '?') cap = i + 1 < s.size() && s[i + 1] == ' ';
        else if (std::isalnum(static_cast<unsigned char>(ch))) cap = false;
    }
}

}  // namespace

std::string fill(const Library& lib, const std::string& text, const Ctx& c, const Rng& rnd) {
    std::map<std::string, std::string> cache;
    std::string s = expand(lib, text, c, cache, rnd);
    for (size_t p; (p = s.find("  ")) != std::string::npos;) s.erase(p, 1);
    fix_articles(s);
    capitals(s);
    return trim(s);
}

bool fits(const Line& l, const Ctx& c) {
    for (const auto& n : l.needs) if (!c.slots.count(n)) return false;
    for (const auto& [key, vals] : l.filter) {
        auto in = [&](const std::string& v) { return contains(vals, v); };
        if (key == "mood" && !in(c.mood)) return false;
        if (key == "age" && !in(age_name(c.age))) return false;
        if (key == "sex" && !(c.person && in(std::string(1, c.person->sex)))) return false;
        if (key == "role") {
            bool any = false;
            if (c.person) for (const auto& r : vals) any = any || c.person->has_role(r);
            if (!any) return false;
        }
        if (key == "not_role" && c.person)
            for (const auto& r : vals) if (c.person->has_role(r)) return false;
        if (key == "kind" && !(c.person && in(c.person->kind))) return false;
        if (key == "vehicle" && !in(c.vehicle)) return false;
        if (key == "era" && !in(c.era)) return false;
        if (key == "class" && !in(c.cls)) return false;
        if (key == "model" && !in(c.model)) return false;
        if (key == "not_model" && in(c.model)) return false;
        if (key == "twist" && !in(c.twist)) return false;
        if (key == "season" && !in(c.when.season())) return false;
        if (key == "month" && !in(std::to_string(c.when.month))) return false;
        if (key == "holiday" && !in(c.when.holiday())) return false;
        if (key == "time" && !in(c.when.time())) return false;
        if (key == "weather" && !in(c.when.weather)) return false;
        if (key == "result" && !in(c.result)) return false;
        if (key == "event" && !in(c.event)) return false;
        if (key == "region" && !in(c.event)) return false;
        if (key == "notice" && !in(c.notice)) return false;
        if (key == "back" && !in(c.back ? "yes" : "no")) return false;
        if (key == "was") {
            auto it = c.slots.find("_was");
            if (it == c.slots.end() || !in(it->second)) return false;
        }
    }
    return true;
}

const Line* pick_line_in(const Library& lib, const State& st, const std::string& cat, const Ctx& c, const Rng& rnd, bool own_only);

// Santa, Mrs. Claus and the elves (role north_pole) say lines written for them (role=santa, mrs_claus, elf or
// north_pole) wherever a category has one that fits; only where none does do they fall back to the everyday lines.
const Line* pick_line(const Library& lib, const State& st, const std::string& cat, const Ctx& c, const Rng& rnd) {
    if (c.person && c.person->has_role("north_pole"))
        if (const Line* l = pick_line_in(lib, st, cat, c, rnd, true)) return l;
    return pick_line_in(lib, st, cat, c, rnd, false);
}

const Line* pick_line_in(const Library& lib, const State& st, const std::string& cat, const Ctx& c, const Rng& rnd, bool own_only) {
    const auto& all = lib.lines(cat);
    std::vector<const Line*> best;
    std::vector<float> weights;
    int best_tier = 99;
    const std::vector<uint32_t>* said = nullptr;
    if (c.person) if (auto it = st.said.find(c.person->id); it != st.said.end()) said = &it->second;
    size_t oldest_pos = SIZE_MAX;
    const Line* oldest = nullptr;
    for (const auto& l : all) {
        if (!fits(l, c)) continue;
        if (own_only && !l.filter.count("role")) continue;
        int tier = 0;
        size_t said_pos = SIZE_MAX;
        if (said) {
            auto it = std::find(said->begin(), said->end(), l.id);
            if (it != said->end()) said_pos = size_t(it - said->begin());
        }
        const bool heard = std::find(st.recent.begin(), st.recent.end(), l.id) != st.recent.end();
        if (said_pos != SIZE_MAX) tier = 2;
        else if (heard) tier = 1;
        if (tier == 2) {  // every fitting line said: the one said longest ago
            if (said_pos < oldest_pos) { oldest_pos = said_pos; oldest = &l; }
            continue;
        }
        if (tier < best_tier) { best_tier = tier; best.clear(); weights.clear(); }
        if (tier == best_tier) {
            float w = 1.0f;  // lines written for this exact moment win more often
            for (const char* k : {"role", "season", "holiday", "weather", "time", "vehicle", "back", "event", "month", "notice", "kind", "sex"})
                if (l.filter.count(k)) w += (std::string(k) == "holiday" ? 2.0f : std::string(k) == "role" ? 1.0f : 0.6f);
            best.push_back(&l);
            weights.push_back(w);
        }
    }
    if (best.empty()) return oldest;
    float total = 0;
    for (float w : weights) total += w;
    float r = rnd() * total;
    for (size_t i = 0; i < best.size(); ++i) {
        if (r < weights[i]) return best[i];
        r -= weights[i];
    }
    return best.back();
}

void remember(State& st, const std::string& person, uint32_t id) {
    st.recent.push_back(id);
    while (st.recent.size() > kRecent) st.recent.pop_front();
    if (person.empty()) return;
    auto& v = st.said[person];
    if (std::find(v.begin(), v.end(), id) != v.end()) ++st.repeats;
    v.erase(std::remove(v.begin(), v.end(), id), v.end());
    v.push_back(id);
    if (v.size() > kPerPerson) v.erase(v.begin());
}

std::string say(const Library& lib, State& st, const std::string& cat, const Ctx& c, const Rng& rnd, std::string* then) {
    const Line* l = pick_line(lib, st, cat, c, rnd);
    if (!l) return {};
    if (c.person) if (auto it = st.said.find(c.person->id); it != st.said.end() && std::find(it->second.begin(), it->second.end(), l->id) != it->second.end())
    {
        ++st.repeat_cats[cat];
        if (std::getenv("GH_TALK_WHY")) std::printf("  again: %s %s: %s\n", c.person->id.c_str(), cat.c_str(), l->text.c_str());
    }
    remember(st, c.person ? c.person->id : std::string(), l->id);
    if (then) *then = l->then;
    return fill(lib, l->text, c, rnd);
}

std::string holiday_part_theme(const std::string& name) {
    std::string n = name;
    while (!n.empty() && n.back() == ' ') n.pop_back();
    static const std::map<std::string, std::string> themes = {
        {"Reindeer Antlers", "christmas"}, {"Reindeer Nose", "christmas"}, {"Roof String Lights", "christmas"},
        {"Grille Wreath", "christmas"}, {"Pumpkin Hood Ornament", "halloween"}, {"Mirror Bat Wings", "halloween"},
        {"Cobweb", "halloween"}, {"Fender Pumpkin", "halloween"}, {"Parade Flags", "july4"}, {"Parade Streamers", "july4"}, {"Bunny Ears", "easter"}, {"Bunny Tail", "easter"},
        {"Cupid Hood Ornament", "valentine"}, {"Heart Lights", "valentine"}};
    auto it = themes.find(n);
    return it == themes.end() ? std::string() : it->second;
}

std::string short_car_name(const std::string& name, int car_id) {
    static const std::map<int, std::string> official = {
        {4, "Mustang"}, {6, "Checker Cab"}, {8, "pickup"}, {20, "T-Bird"}, {21, "Escort"}, {23, "Econoline"}, {31, "Fairmont"},
        {33, "Torino"}, {37, "Bronco"}, {60, "F-350"}, {88, "dune buggy"}, {127, "Indy car"}, {1225, "sleigh"}};
    if (auto it = official.find(car_id); it != official.end()) return it->second;
    std::vector<std::string> words = split(name, ' ');
    // drop years and the maker ("2004 Honda Civic" -> "Civic")
    static const std::vector<std::string> makers = {"ford", "chevy", "chevrolet", "dodge", "honda", "toyota", "nissan", "harley",
        "harley-davidson", "yamaha", "kawasaki", "suzuki", "ducati", "bmw", "triumph", "jeep", "pontiac", "buick", "gmc", "mazda",
        "subaru", "vw", "volkswagen", "polaris", "can-am", "indian", "vespa", "kia", "hyundai", "mitsubishi", "chrysler", "plymouth",
        "mercury", "lincoln", "cadillac", "saturn", "scion", "ktm", "husqvarna", "moto", "guzzi", "aprilia", "royal", "enfield"};
    std::vector<std::string> keep;
    for (const auto& w : words) {
        const std::string l = lower(w);
        const bool year = l.size() >= 2 && std::all_of(l.begin(), l.end(), [](char ch) { return std::isdigit(static_cast<unsigned char>(ch)) || ch == '\''; });
        if (year || contains(makers, l)) continue;
        keep.push_back(w);
    }
    if (keep.empty()) return name;
    std::string s;
    for (size_t i = 0; i < keep.size() && i < 2; ++i) s += (i ? " " : "") + keep[i];
    return s;
}

std::string vehicle_group(const std::string& kind_id) {
    if (kind_id == "bike") return "bike";
    if (kind_id == "atv" || kind_id == "kart" || kind_id == "offroad" || kind_id == "minibike") return "offroad";
    if (kind_id == "rig" || kind_id == "semi_trailer") return "rig";
    if (kind_id == "camper" || kind_id == "rv" || kind_id == "trailer") return "camper";
    return "car";
}


// ---- Vehicles and their owners (customers that fit the vehicle) ----

std::string era_of(int year) {
    if (year <= 0) return "older";
    if (year < 1945) return "antique";
    if (year <= 1975) return "classic";
    if (year <= 1990) return "older";
    return "modern";
}

const std::vector<std::string>& vehicle_classes() {
    static const std::vector<std::string> v = {"family", "work", "muscle", "luxury", "cab", "hotrod", "race", "holiday", "cruiser",
                                               "tourer", "sport", "dirt", "scooter", "standard", "police", "offroad", "camper", "rig"};
    return v;
}

bool parse_vehicles(const std::string& text, Library& lib, std::string& error) {
    int n = 0;
    for (const auto& raw : split(text, '\n')) {
        ++n;
        std::string s = trim(raw);
        if (s.empty() || s[0] == ';') continue;
        auto cols = split(s, '|');
        for (auto& c : cols) c = trim(c);
        if (cols.size() < 3 || cols[0].empty()) { error = "talk/vehicles.txt:" + std::to_string(n) + ": folder | year | class"; return false; }
        VehicleTag v;
        v.year = std::atoi(cols[1].c_str());
        v.era = era_of(v.year);
        v.cls = cols[2];
        if (!contains(vehicle_classes(), v.cls)) { error = "talk/vehicles.txt:" + std::to_string(n) + ": unknown class '" + v.cls + "'"; return false; }
        if (cols.size() > 3) for (const auto& r : split(cols[3], ' ')) if (!r.empty()) v.owners.push_back(r);
        lib.vehicles[lower(cols[0])] = v;
    }
    return true;
}

VehicleTag vehicle_tag(const Library& lib, const CarInfo* car, const std::string& kind_id) {
    VehicleTag v;
    const std::string g = vehicle_group(kind_id);
    v.cls = g == "bike" ? "standard" : g == "offroad" ? "offroad" : g == "camper" ? "camper" : g == "rig" ? "rig" : "family";
    if (!car) return v;
    if (auto it = lib.vehicles.find(lower(car->folder)); it != lib.vehicles.end()) v = it->second;
    else {
        int year = car->year;
        if (year <= 0) {  // "1967 Ford Mustang", "2005 Honda Ruckus"
            for (const auto& w : split(car->name, ' '))
                if (w.size() == 4 && std::all_of(w.begin(), w.end(), [](char ch) { return std::isdigit(static_cast<unsigned char>(ch)); })) {
                    const int y = std::atoi(w.c_str());
                    if (y >= 1890 && y <= 2030) { year = y; break; }
                }
        }
        v.year = year;
        v.era = era_of(year);
    }
    if (car->year > 0) { v.year = car->year; v.era = era_of(car->year); }  // the Car Editor's Year wins
    if (!car->cls.empty() && contains(vehicle_classes(), car->cls)) v.cls = car->cls;
    if (!car->owner_roles.empty()) v.owners = car->owner_roles;  // G5: the Car Editor's owners win
    if (!car->surprise_owner.empty()) v.surprise = car->surprise_owner;
    return v;
}

namespace {
struct Affinity { const char* cls; float teen, young, adult, senior; std::vector<std::string> roles; float boost; };
const std::vector<Affinity>& affinities() {
    static const std::vector<Affinity> a = {
        {"family", 0.5f, 1.0f, 2.0f, 1.0f, {"soccer_mom", "parent", "teacher", "office", "nurse", "librarian", "pastor"}, 2.0f},
        {"work", 0.3f, 1.0f, 1.5f, 1.0f, {"farmer", "rancher", "contractor", "worker", "trucker", "cowboy", "mailman", "fisher", "hunter"}, 3.0f},
        {"muscle", 0.4f, 1.5f, 1.3f, 1.0f, {"greaser", "jock", "racer", "rocker"}, 2.0f},
        {"luxury", 0.2f, 0.6f, 1.2f, 2.0f, {"rich", "boss", "businessman", "lawyer", "doctor", "mayor", "dentist", "realtor"}, 2.5f},
        {"cab", 0.2f, 1.0f, 1.5f, 1.0f, {"worker", "office"}, 1.5f},
        {"hotrod", 0.6f, 1.5f, 1.0f, 0.8f, {"greaser", "rocker", "daredevil", "racer", "hippie"}, 2.0f},
        {"race", 0.15f, 1.5f, 1.0f, 0.5f, {"racer", "daredevil"}, 5.0f},
        {"holiday", 1.0f, 1.0f, 1.0f, 1.0f, {}, 1.0f},
        {"cruiser", 0.3f, 1.0f, 1.5f, 1.0f, {"biker"}, 3.0f},
        {"tourer", 0.1f, 0.5f, 1.5f, 2.0f, {"biker", "colonel"}, 2.0f},
        {"sport", 0.6f, 2.0f, 1.0f, 0.3f, {"racer", "sport_rider", "jock"}, 3.0f},
        {"dirt", 1.5f, 1.5f, 1.0f, 0.4f, {"daredevil", "skater", "outdoors", "ranger"}, 2.0f},
        {"scooter", 1.5f, 1.5f, 0.8f, 1.0f, {"college_kid", "student", "scooter", "waitress", "pizza_guy", "hippie", "courier"}, 2.0f},
        {"standard", 1.0f, 1.0f, 1.0f, 1.0f, {"biker"}, 1.5f},
        {"police", 0.1f, 1.0f, 1.0f, 0.5f, {"cop", "sheriff", "deputy"}, 6.0f},
        {"offroad", 1.2f, 1.2f, 1.0f, 0.5f, {"outdoors", "ranger", "farmer", "hunter"}, 2.0f},
        {"camper", 0.1f, 0.7f, 1.5f, 2.0f, {}, 1.0f},
        {"rig", 0.05f, 1.0f, 1.5f, 1.0f, {"trucker"}, 5.0f},
    };
    return a;
}
}  // namespace

float age_fit(const VehicleTag& v, Age a) {
    const int i = a == Age::teen ? 0 : a == Age::young ? 1 : a == Age::adult ? 2 : 3;
    static const float era_w[4][4] = {{0.15f, 0.5f, 1.0f, 3.0f}, {0.4f, 0.8f, 1.0f, 1.5f}, {0.8f, 1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 0.8f}};
    const int e = v.era == "antique" ? 0 : v.era == "classic" ? 1 : v.era == "modern" ? 3 : 2;
    float f = era_w[e][i];
    for (const auto& x : affinities())
        if (v.cls == x.cls) { const float w[4] = {x.teen, x.young, x.adult, x.senior}; f *= w[i]; }
    return f;
}

float owner_fit(const VehicleTag& v, const Person& p, Age a) {
    float f = age_fit(v, a);
    for (const auto& x : affinities())
        if (v.cls == x.cls) for (const auto& r : x.roles) if (p.has_role(r)) { f *= x.boost; break; }
    if (v.era == "antique" && p.has_role("collector")) f *= 3.0f;
    for (const auto& r : v.owners) if (p.has_role(r)) { f *= 3.0f; break; }
    if (!v.surprise.empty() && p.has_role(v.surprise)) f = std::max(f, 0.25f);  // G5: an odd match that gets a twist story
    return f;
}

// ---- Jobs ----

namespace {

constexpr size_t kRequestRoom = 250;  // the request before extras (career.cpp kMaxRequest 320 holds the extras too)

nlohmann::json& talk_of(Job& j) {
    if (!j.talk.is_object()) j.talk = nlohmann::json::object();
    return j.talk;
}

Ctx ctx_for(const Library& lib, const Job& j, const DressInput& in) {
    Ctx c;
    const auto& t = j.talk;
    if (t.is_object()) {
        c.person = lib.person(t.value("person", std::string()));
        if (auto a = age_from(t.value("age", std::string("adult")))) c.age = *a;
        c.mood = t.value("mood", std::string("neutral"));
        c.car = t.value("car", std::string());
        c.era = t.value("era", std::string());
        c.cls = t.value("class", std::string());
        c.model = t.value("model", std::string());
        c.twist = t.value("twist", std::string());
        c.back = t.value("back", false);
        if (t.contains("slots") && t["slots"].is_object())
            for (auto it = t["slots"].begin(); it != t["slots"].end(); ++it)
                if (it.value().is_string()) c.slots[it.key()] = it.value().get<std::string>();
        c.slots["_was"] = c.mood;
    }
    c.vehicle = vehicle_group(in.kind_id);
    c.noun = in.noun;
    c.when = in.when;
    if (c.car.empty() && in.car) c.car = short_car_name(in.car->name, in.car->id);
    return c;
}

// Family words fixed for the whole job (the request and the pickup both say "my son").
void fix_family(const Library& lib, Ctx& c, const Rng& rnd) {
    for (const char* s : {"kid", "grandkid", "parent", "parents", "spouse", "sibling", "friend"}) {
        if (c.slots.count(s)) continue;
        std::string v = family_word(s, c, lib, rnd);
        if (!v.empty()) c.slots[s] = v;
    }
}

void save_slots(Job& j, const Ctx& c) {
    auto& t = talk_of(j);
    for (const auto& [k, v] : c.slots)
        if (!k.empty() && k[0] != '_') t["slots"][k] = v;
}

std::string pick_mood(const Person& p, const Ctx& c, const Rng& rnd) {
    // neutral (the old way) stays common; every other mood gets its turn. Roles lean a little.
    std::vector<std::pair<std::string, float>> w = {
        {"neutral", 2.2f}, {"worried", 1.3f}, {"angry", 0.9f}, {"embarrassed", 0.9f}, {"excited", 1.0f}, {"sad", 0.6f}, {"crying", 0.3f},
        {"smug", 0.7f}, {"panicked", 0.5f}, {"shifty", 0.35f}, {"exhausted", 0.5f}, {"unimpressed", 0.45f}, {"happy", 0.8f}};
    auto bump = [&](const std::string& m, float f) { for (auto& [k, v] : w) if (k == m) v *= f; };
    if (p.has_role("shady")) { bump("shifty", 6); bump("smug", 1.5f); }
    if (p.has_role("cop")) { bump("shifty", 0); bump("crying", 0.3f); bump("exhausted", 2); bump("unimpressed", 2); }
    if (p.has_role("granny")) { bump("worried", 1.6f); bump("happy", 1.6f); bump("shifty", 0.2f); }
    if (p.has_role("cranky")) { bump("angry", 2.5f); bump("unimpressed", 3); bump("excited", 0.3f); }
    if (p.has_role("jock") || p.has_role("greaser")) { bump("smug", 2); bump("excited", 1.5f); }
    if (p.has_role("nerd") || p.has_role("meek")) { bump("embarrassed", 2); bump("worried", 1.5f); bump("angry", 0.4f); }
    if (p.has_role("racer")) { bump("excited", 1.6f); bump("smug", 1.5f); }
    if (p.has_role("north_pole")) { bump("shifty", 0); bump("angry", 0.3f); bump("unimpressed", 0.5f); bump("crying", 0.4f); bump("excited", 1.8f); bump("happy", 1.6f); bump("worried", 1.3f); }
    if (p.has_role("worker") || p.has_role("office")) { bump("exhausted", 2); }
    if (c.age == Age::teen) { bump("embarrassed", 2); bump("panicked", 1.5f); bump("excited", 1.5f); bump("crying", 1.5f); }
    if (c.age == Age::senior) { bump("panicked", 0.5f); bump("exhausted", 0.6f); }
    float total = 0;
    for (auto& [k, v] : w) total += v;
    float r = rnd() * total;
    for (auto& [k, v] : w) { if (r < v) return k; r -= v; }
    return "neutral";
}

// Rigs and campers are new: until people.json tags anyone with them, car people bring them in.
std::string fit_group(const Library& lib, const std::string& vehicle) {
    if (vehicle != "rig" && vehicle != "camper") return vehicle;
    for (const auto& p : lib.cast) if (contains(p.vehicles, vehicle)) return vehicle;
    return "car";
}

const Person* pick_person(const Library& lib, State& st, const std::string& vehicle_in, const Rng& rnd,
                          const VehicleTag* tag = nullptr) {
    const std::string vehicle = fit_group(lib, vehicle_in);
    std::vector<const Person*> ok, oneoffs;
    std::vector<std::string> lately;  // the last few customers: not again so soon
    {
        std::vector<std::pair<int, std::string>> by_last;
        for (const auto& [id, l] : st.people) by_last.push_back({l.last, id});
        std::sort(by_last.rbegin(), by_last.rend());
        for (size_t i = 0; i < by_last.size() && i < 3; ++i) lately.push_back(by_last[i].second);
    }
    const bool riders = vehicle == "bike" && rnd() < 0.7f;
    for (const auto& p : lib.cast) {
        if (!p.walks_in() || !p.fits_vehicle(vehicle)) continue;
        if (contains(lately, p.id)) continue;
        if (riders && !(p.has_role("biker") || contains(p.vehicles, "bike"))) continue;
        if (vehicle == "offroad" && !p.vehicles.empty() && !contains(p.vehicles, "offroad")) continue;
        (p.kind == "oneoff" ? oneoffs : ok).push_back(&p);
    }
    // One-offs: a shuffled deck, each once until all have been met.
    if (!oneoffs.empty() && rnd() < 0.3f) {
        st.deck.erase(std::remove_if(st.deck.begin(), st.deck.end(), [&](const std::string& id) { return !lib.person(id); }), st.deck.end());
        if (st.deck.empty()) {
            for (const auto& p : lib.cast) if (p.kind == "oneoff") st.deck.push_back(p.id);
            for (size_t i = st.deck.size(); i > 1; --i) std::swap(st.deck[i - 1], st.deck[pick(i, rnd)]);
        }
        for (size_t i = st.deck.size(); i-- > 0;) {
            const Person* p = lib.person(st.deck[i]);
            if (p && std::find(oneoffs.begin(), oneoffs.end(), p) != oneoffs.end()) {
                st.deck.erase(st.deck.begin() + long(i));
                return p;
            }
        }
    }
    if (ok.empty()) ok = oneoffs;
    if (ok.empty())
        for (const auto& p : lib.cast) if (p.walks_in()) ok.push_back(&p);
    if (ok.empty()) return nullptr;
    // With hundreds of people (faces thread), a shop still grows its regulars: each role's own regular comes more
    // often than its other versions, and anyone met before is likelier to come back.
    // The vehicle leans who brings it (an antique: mostly seniors and collectors), and now and then someone who
    // doesn't fit at all turns up with it on purpose: they get a twist story (inherited it, won it in a raffle...).
    const bool force_odd = std::getenv("GH_TWIST") != nullptr;  // tests/manual pictures: always the odd owner
    if (tag && (rnd() < 0.12f || force_odd)) {
        std::vector<const Person*> odd;
        for (const auto* p : ok) if (age_fit(*tag, p->age) <= 0.3f) odd.push_back(p);
        if (!odd.empty()) return odd[pick(odd.size(), rnd)];
    }
    std::vector<float> weight(ok.size());
    float total = 0;
    for (size_t i = 0; i < ok.size(); ++i) {
        const auto met = st.people.find(ok[i]->id);
        weight[i] = (ok[i]->kind == "variant" ? 1.0f : 3.0f) * (met != st.people.end() && met->second.jobs > 0 ? 5.0f : 1.0f);
        if (tag) weight[i] *= std::max(0.05f, owner_fit(*tag, *ok[i], ok[i]->age));
        total += weight[i];
    }
    float r = std::min(rnd(), 0.99999f) * total;
    for (size_t i = 0; i < ok.size(); ++i) {
        if (r < weight[i]) return ok[i];
        r -= weight[i];
    }
    return ok.back();
}

Age older(Age a) { return a == Age::teen ? Age::young : a == Age::young ? Age::adult : a; }

std::string join_said(const std::vector<std::string>& parts) {
    std::string s;
    for (const auto& p : parts) if (!p.empty()) s += (s.empty() ? "" : " ") + p;
    return s;
}

}  // namespace

std::string job_person(const Job& j) { return j.talk.is_object() ? j.talk.value("person", std::string()) : std::string(); }
std::string job_mood(const Job& j) { return j.talk.is_object() ? j.talk.value("mood", std::string("neutral")) : std::string("neutral"); }
bool job_flag(const Job& j, const char* flag) { return j.talk.is_object() && j.talk.value(flag, false); }

std::string portrait(const Person& p, const std::string& mood, const AssetPack& pack) {
    if (!p.portraits.empty()) {
        const std::string near = positive_mood(mood) ? "happy" : mood == "crying" ? "sad" : "neutral";
        for (const std::string& m : {mood, near, std::string("neutral"), std::string("happy")}) {
            const std::string f = p.portraits + "/" + m + ".jpg";
            if (pack.exists(f)) return f;
        }
    }
    if (positive_mood(mood) || mood == "neutral") return p.happy.empty() ? p.sad : p.happy;
    return p.sad.empty() ? p.happy : p.sad;
}

// An elf with a December errand: a car meant as somebody's Christmas present, taken for a joyride first.
const Person* north_pole_elf(const Library& lib, const State& st, const Rng& rnd) {
    std::vector<const Person*> elves;
    for (const auto& p : lib.cast)
        if (p.has_role("elf")) elves.push_back(&p);
    (void)st;
    return elves.empty() ? nullptr : elves[pick(elves.size(), rnd)];
}

// Who brings Santa's Sleigh in: the North Pole only (elves most often, then Mrs. Claus, then Santa himself),
// not the same one twice in a row when there's a choice. nullptr when people.json has none of them.
const Person* north_pole_person(const Library& lib, const State& st, const Rng& rnd) {
    std::string last;
    int last_at = -1;
    for (const auto& [id, l] : st.people)
        if (l.last > last_at) { last_at = l.last; last = id; }
    std::vector<const Person*> who;
    std::vector<float> w;
    for (int pass = 0; pass < 2 && who.empty(); ++pass)
        for (const auto& p : lib.cast) {
            if (!p.has_role("north_pole") || (pass == 0 && p.id == last)) continue;
            who.push_back(&p);
            w.push_back(p.has_role("mrs_claus") ? 2.3f : p.has_role("santa") ? 1.8f : 1.0f);
        }
    if (who.empty()) return nullptr;
    float total = 0;
    for (float x : w) total += x;
    float r = std::min(rnd(), 0.99999f) * total;
    for (size_t i = 0; i < who.size(); ++i) {
        if (r < w[i]) return who[i];
        r -= w[i];
    }
    return who.back();
}

bool dress_job(const Library& lib, State& st, Job& job, const DressInput& in, const Rng& rnd) {
    if (lib.cast.empty() || lib.cats.empty()) return false;
    ++st.counter;
    const std::string vehicle = vehicle_group(in.kind_id);
    const std::string car = in.car ? short_car_name(in.car->name, in.car->id) : in.noun;

    // A follow-up that's due (two-part jobs, grow-ups), or a referral, comes first.
    // Santa's Sleigh: mostly the North Pole, now and then someone from town who borrowed it (it never bounces a
    // check either way). December car jobs: once in a while an elf with a present that went for a joyride.
    const bool sleigh = in.car && in.car->id == kSantaCarId;
    const Person* who = nullptr;
    if (sleigh && rnd() < kSleighNorthPole) who = north_pole_person(lib, st, rnd);
    else if (!sleigh && in.car && in.when.month == 12 && in.when.day <= 24 && vehicle == "car" && rnd() < kElfErrand)
        who = north_pole_elf(lib, st, rnd);
    const bool north_pole = who != nullptr;  // the Sleigh: follow-ups, referrals and the 1999 talk wait for another job
    std::string follow, referrer;
    bool referral_bad = false;
    for (size_t i = 0; !north_pole && i < st.pending.size(); ++i) {
        auto& p = st.pending[i];
        if (p.event == "payback" || st.counter < p.due) continue;
        const bool last_chance = p.until > 0 && st.counter >= p.until;
        if (p.event == "refer_good" || p.event == "refer_bad") {
            const Person* from = lib.person(p.person);
            if (from) { referrer = from->call.empty() ? std::string() : from->call; referral_bad = p.event == "refer_bad"; }
            st.pending.erase(st.pending.begin() + long(i));
            if (referrer.empty()) { --i; continue; }
            break;
        }
        const Person* q = lib.person(p.person);
        if (p.event.rfind("parent:", 0) == 0 || p.event.rfind("teen:", 0) == 0 || p.event.rfind("cop:", 0) == 0 ||
            p.event.rfind("other:", 0) == 0) {
            // someone else comes about it: a parent, the teen, a police officer
            const std::string want = p.event.substr(0, p.event.find(':'));
            std::vector<const Person*> c;
            for (const auto& x : lib.cast) {
                if (!x.walks_in() || !x.fits_vehicle(fit_group(lib, vehicle))) continue;
                if (want == "parent" && x.age == Age::adult) c.push_back(&x);
                if (want == "teen" && x.age == Age::teen) c.push_back(&x);
                if (want == "cop" && x.has_role("cop")) c.push_back(&x);
                if (want == "other" && x.id != p.person) c.push_back(&x);
            }
            q = c.empty() ? nullptr : c[pick(c.size(), rnd)];
        }
        if (q && q->fits_vehicle(fit_group(lib, vehicle)) && (last_chance || rnd() < 0.5f)) {
            who = q;
            follow = p.event;
            st.pending.erase(st.pending.begin() + long(i));
            break;
        }
        if (p.until > 0 && st.counter > p.until) { st.pending.erase(st.pending.begin() + long(i)); --i; }
    }
    // Now and then the customer the old way picked talks the 1999 way (their own greeting, the old words).
    bool legacy_plain = false;
    if (!who && referrer.empty() && !job.images.empty() && rnd() < 0.22f && !std::getenv("GH_TWIST")) {
        std::string f = job.images[0];
        f = f.substr(f.rfind('/') + 1);
        if (size_t d = f.rfind("-s."); d != std::string::npos) f = f.substr(0, d);
        const Person* q = lib.person(lower(f));
        if (q && !q->pre.empty() && q->fits_vehicle(fit_group(lib, vehicle))) { who = q; legacy_plain = true; }
    }
    const VehicleTag vtag = vehicle_tag(lib, in.car, in.kind_id);
    if (!who) who = pick_person(lib, st, vehicle, rnd, &vtag);
    // N4 quick service (service.h): the first service the job is for ("oil" of "oil,wipers"), "" for a repair
    std::string service = job.talk.is_object() ? job.talk.value("service", std::string()) : std::string();
    if (size_t k = service.find(','); k != std::string::npos) service.resize(k);
    if (!who) return false;

    Ctx c;
    c.person = who;
    auto log = st.people.find(who->id);
    c.back = log != st.people.end() && log->second.jobs > 0;
    c.age = who->age;
    if (c.back && log->second.grown) c.age = older(c.age);
    c.vehicle = vehicle;
    c.noun = in.noun;
    c.car = car;
    c.era = vtag.era;
    c.cls = vtag.cls;
    c.model = in.car ? lower(in.car->folder) : std::string();
    c.when = in.when;
    if (c.back && !log->second.last_car.empty()) c.slots["lastcar"] = log->second.last_car;
    if (!in.lot.empty()) c.slots["mycar"] = in.lot[pick(in.lot.size(), rnd)];
    if (!referrer.empty()) c.slots["referrer"] = referrer;
    fix_family(lib, c, rnd);
    bool twin_met = false;  // twins (people.json "twin"): {twin} is the other one's first name
    if (const Person* tw = who->twin.empty() ? nullptr : lib.person(who->twin)) {
        std::string n = !tw->name.empty() ? tw->name : tw->call;
        if (size_t sp = n.find(' '); sp != std::string::npos) n.resize(sp);
        c.slots["twin"] = n;
        auto tl = st.people.find(tw->id);
        twin_met = tl != st.people.end() && tl->second.jobs > 0 && !c.back && rnd() < 0.7f;
    }
    c.mood = pick_mood(*who, c, rnd);
    if (referral_bad && rnd() < 0.6f) c.mood = "unimpressed";

    auto& t = talk_of(job);
    t["person"] = who->id;
    t["age"] = age_name(c.age);
    t["car"] = car;
    t["back"] = c.back;
    t["vehicle"] = vehicle;
    t["era"] = c.era;
    t["class"] = c.cls;
    if (!c.model.empty()) t["model"] = c.model;
    // An owner who doesn't fit the vehicle (a teen with a Model T) says why: a twist story with its own lines.
    if (follow.empty() && referrer.empty() && !legacy_plain && service.empty() && vtag.cls != "holiday" && age_fit(vtag, c.age) <= 0.3f) {
        static const std::vector<std::pair<const char*, std::vector<Age>>> kinds = {
            {"inherited", {Age::teen, Age::young, Age::adult, Age::senior}}, {"raffle", {Age::teen, Age::young, Age::adult, Age::senior}},
            {"barn", {Age::young, Age::adult, Age::senior}}, {"saved", {Age::teen, Age::young}}, {"borrowed", {Age::teen, Age::young}},
            {"restoring", {Age::teen, Age::young}}, {"late", {Age::adult, Age::senior}}, {"gift", {Age::senior}}};
        std::vector<std::string> can;
        for (const auto& [k, ages] : kinds) {
            if (std::find(ages.begin(), ages.end(), c.age) == ages.end()) continue;
            Ctx probe = c;
            probe.twist = k;
            for (const char* m : {"neutral", "happy", "excited", "sad", "worried", "embarrassed", "smug"}) {
                probe.mood = m;
                if (pick_line(lib, st, "twist", probe, rnd)) { can.push_back(k); break; }
            }
        }
        if (!can.empty()) { c.twist = can[pick(can.size(), rnd)]; t["twist"] = c.twist; }
    }
    // December: a townsperson who has Santa's Sleigh on loan, or an elf with a present that went for a joyride.
    if (sleigh && !north_pole && follow.empty() && referrer.empty() && !legacy_plain) { c.twist = "sleigh_loan"; t["twist"] = c.twist; }
    if (north_pole && !sleigh) { c.twist = "elf_errand"; t["twist"] = c.twist; }

    std::string damage;
    for (const auto& ph : job.phases) if (ph.type == 1) { damage = ph.text; break; }
    std::string old_request = job.request();

    std::vector<std::string> said;
    std::string then;
    if (!follow.empty()) {  // the second part of a story
        std::string ev = follow.substr(follow.find(':') == std::string::npos ? 0 : follow.find(':') + 1);
        c.event = ev;
        // the line decides the mood: try each mood the follow-ups for this event allow
        const Line* l = nullptr;
        std::vector<std::string> ms;
        for (const auto& fl : lib.lines("follow"))
            if (auto it = fl.filter.find("event"); it != fl.filter.end() && contains(it->second, ev))
                if (auto m = fl.filter.find("mood"); m != fl.filter.end()) for (const auto& x : m->second) if (!contains(ms, x)) ms.push_back(x);
        if (ms.empty()) ms.push_back(c.mood);
        if (ev == "grownup") c.age = older(who->age);
        for (size_t k = 0; k < ms.size() && !l; ++k) {
            c.mood = ms[(k + pick(ms.size(), rnd)) % ms.size()];
            l = pick_line(lib, st, "follow", c, rnd);
        }
        if (l) {
            remember(st, who->id, l->id);
            said.push_back(fill(lib, l->text, c, rnd));
            then = l->then;
            if (ev == "grownup") {
                st.people[who->id].grown = true;
                c.age = older(who->age);
                t["age"] = age_name(c.age);
            }
        }
        c.event.clear();
        t["follow"] = ev;
    }

    // Mood events (B7 rush, D5 mystery, D4 haggle, D3 phone call, D9 bad payer).
    if (c.mood == "panicked" && !legacy_plain && job_timers() != JobTimers::off) t["rush"] = true;  // a rush needs a clock
    int region = 0;
    {
        int counts[4] = {0, 0, 0, 0};
        if (in.def)
            for (const auto& r : job.start)
                if (r.type == 0) if (const PartDef* d = in.def->part(r.subject)) ++counts[int(d->region)];
        int best = 0;
        for (int r = 1; r < 4; ++r) if (counts[r] > best) { best = counts[r]; region = r; }
    }
    const bool mystery = !legacy_plain && !job.diag.is_object() && follow.empty() && service.empty() && region != 2 && region != 0 && in.def && job.start.size() <= 6 &&
                         st.counter - st.last_mystery >= 5 && rnd() < 0.12f;
    if (mystery) { t["mystery"] = true; t["region"] = region; st.last_mystery = st.counter; }
    const bool force_haggle = std::getenv("GH_HAGGLE") != nullptr;  // tests and screenshots: every customer haggles
    if (!legacy_plain && job.fee >= 60 && c.mood != "panicked" &&
        (force_haggle || (st.counter - st.last_haggle >= 4 &&
                          rnd() < (c.mood == "shifty" || c.mood == "smug" || c.mood == "unimpressed" ? 0.3f : 0.1f)))) {
        t["haggle"] = true;
        const float f = 0.72f + 0.12f * rnd();
        t["offer"] = std::max(20.0f, std::round(job.fee * f / 5.0f) * 5.0f);
        st.last_haggle = st.counter;
    }
    if (in.skill >= 1 && st.counter - st.last_call >= 3 && rnd() < 0.18f) {
        t["call"] = true;
        t["call_at"] = 90 + int(rnd() * 240.0f);
        st.last_call = st.counter;
    }
    if (!north_pole && !sleigh && in.skill >= 1 && st.counter - st.last_bad >= 25 && rnd() < (c.mood == "shifty" ? 0.08f : 0.012f)) {
        t["bad"] = true;
        st.last_bad = st.counter;
    }

    if (legacy_plain) {  // the 1999 way, now and then
        t["plain"] = true;
        t["mood"] = "neutral";
        c.mood = "neutral";
    } else {
        t["mood"] = c.mood;
        if (said.empty()) {
            if (!referrer.empty()) {
                said.push_back(say(lib, st, referral_bad ? "refer_bad" : "refer", c, rnd));
                if (!referral_bad) t["referred"] = true;
            }
            else if (c.back && rnd() < 0.65f) said.push_back(say(lib, st, "back", c, rnd));
            else if (rnd() < 0.7f) said.push_back(say(lib, st, "greet", c, rnd));
        }
        std::string story_then;
        std::string story;
        if (follow.empty() && !c.twist.empty()) {  // the twist story stands in for the mood story
            Ctx tc = c;
            std::string tw = say(lib, st, "twist", tc, rnd, &story_then);
            for (const char* m : {"neutral", "happy", "excited", "sad", "worried", "embarrassed", "smug"})  // as the twist was picked
                if (tw.empty()) { tc.mood = m; tw = say(lib, st, "twist", tc, rnd, &story_then); }
            story = tw;
        }
        if (story.empty() && follow.empty() && twin_met) story = say(lib, st, "twin", c, rnd);  // the other twin was in before
        if (story.empty() && follow.empty() && !service.empty()) {  // a service: why it's due, never a wreck story
            c.event = service;
            story = say(lib, st, "service", c, rnd);
            c.event.clear();
        } else if (story.empty() && follow.empty() && !mystery) story = say(lib, st, "story", c, rnd, &story_then);
        if (!story.empty()) said.push_back(story);
        if (then.empty()) then = story_then;
        if (mystery) {
            static const char* regions[4] = {"", "engine", "body", "rgear"};
            c.event = regions[region];
            said.push_back(say(lib, st, "mystery", c, rnd));
            c.event.clear();
        } else {
            said.push_back(damage);
        }
        std::string close;
        if (t.value("haggle", false)) {
            c.slots["offer"] = "$" + money(t["offer"].get<float>());
            c.slots["fee"] = "$" + money(job.fee);
            close = say(lib, st, "haggle_ask", c, rnd);
        } else if (t.value("rush", false)) {
            close = say(lib, st, "rush", c, rnd);
        } else if (rnd() < 0.75f) {
            close = say(lib, st, "close", c, rnd);
        }
        said.push_back(close);
        // Fit the box: the greeting goes first, then the closing line (never the haggle ask).
        auto total = [&] { return join_said(said).size(); };
        if (total() > kRequestRoom && said.size() > 2 && follow.empty() && referrer.empty()) said.erase(said.begin());
        if (total() > kRequestRoom && !t.value("haggle", false) && !said.empty()) said.back().clear();
        if (total() > kRequestRoom + 40 && said.size() > 2 && !mystery) {  // still long: the story line goes, damage stays
            for (size_t k = 0; k + 1 < said.size(); ++k) if (said[k] == story && !story.empty()) { said.erase(said.begin() + long(k)); break; }
        }
        if (total() > kRequestRoom + 80 && said.size() > 1 && said.front() != damage)  // a very long parts list: even a
            said.erase(said.begin());                                                     // referral's greeting goes
        std::string request = join_said(said);
        for (auto& ph : job.phases) if (ph.type == 0) { ph.text = request; break; }
        if (mystery && in.def) {  // the hints go vaguer to clearer, the old description last
            job.phases.erase(std::remove_if(job.phases.begin(), job.phases.end(), [](const JobPhase& p) { return p.type == 1; }), job.phases.end());
            auto hints = mystery_hints(lib, st, job, *in.def, in, rnd);
            hints.push_back(damage);
            size_t at = 1;
            for (const auto& h : hints) job.phases.insert(job.phases.begin() + long(std::min(at++, job.phases.size())), JobPhase{1, h, 0});
        }
    }
    if (!then.empty() && !north_pole) t["then"] = then;
    if (in.pack) {
        const std::string pic = portrait(*who, c.mood, *in.pack);
        if (!pic.empty()) {
            if (job.images.empty()) job.images.push_back(pic);
            else job.images[0] = pic;
            if (job.images.size() < 2) job.images.push_back(portrait(*who, "happy", *in.pack));
            else job.images[1] = portrait(*who, "happy", *in.pack);
            for (auto& ph : job.phases) if (ph.type == 0) ph.image = 0;
        }
    }
    (void)old_request;
    save_slots(job, c);
    return true;
}

std::string extra_line(const Library& lib, State& st, const Job& job, const std::string& kind,
                       const std::map<std::string, std::string>& slots, const std::string& fallback, const Rng& rnd) {
    if (!job.talk.is_object()) return fallback;
    DressInput in;
    {
        const std::string g = job.talk.value("vehicle", std::string("car"));
        in.kind_id = g == "bike" ? "bike" : g == "offroad" ? "atv" : g == "rig" ? "rig" : g == "camper" ? "camper" : "car";
    }
    in.noun = in.kind_id == "bike" ? "bike" : "car";
    in.when = When::now();
    Ctx c = ctx_for(lib, job, in);
    for (const auto& [k, v] : slots) c.slots[k] = v;
    std::string s = say(lib, st, "extra_" + kind, c, rnd);
    return s.empty() ? fallback : s;
}

void mood_deal(const Library& lib, State& st, Job& job, const DressInput& in, const Rng& rnd) {
    if (!job.talk.is_object() || job_flag(job, "plain")) return;
    const std::string mood = job_mood(job);
    Ctx c = ctx_for(lib, job, in);
    auto add_line = [&](const std::string& line) {
        if (line.empty()) return false;
        for (auto& ph : job.phases)
            if (ph.type == 0) {
                if (ph.text.size() + 1 + line.size() > 320) return false;
                ph.text += " " + line;
                return true;
            }
        return false;
    };
    Job::Extra* deadline = nullptr;
    for (auto& e : job.extras) if (e.kind == Job::Extra::deadline) deadline = &e;
    if (job_flag(job, "rush")) {  // B7: a short timer and a bigger fee
        job.fee = std::round(job.fee * 1.3f);
        if (deadline) { deadline->minutes = std::min(deadline->minutes, job_minutes(15, in.def)); deadline->pay = std::round(deadline->pay * 1.5f); }
        else {
            Job::Extra e;
            e.kind = Job::Extra::deadline;
            e.minutes = job_minutes(10 + 5 * int(rnd() * 2.999f), in.def);
            e.pay = std::max(40.0f, std::round(job.fee * 0.35f));
            job.extras.push_back(e);  // the rush line already says it
        }
        return;
    }
    if (mood == "angry" && !deadline && job_timers() != JobTimers::off && rnd() < 0.6f) {  // B10: strict on time
        Job::Extra e;
        e.kind = Job::Extra::deadline;
        e.minutes = job_minutes(20 + 5 * int(rnd() * 2.999f), in.def);
        e.pay = std::max(25.0f, std::round(job.fee * 0.2f));
        c.slots["minutes"] = std::to_string(e.minutes);
        if (add_line(say(lib, st, "angry_deadline", c, rnd))) job.extras.push_back(e);
    } else if (mood == "smug" && job.paint < 0 && rnd() < 0.7f) {  // B10: checks the paint closely
        bool painting = false;
        for (const auto& e : job.extras) painting = painting || e.kind == Job::Extra::paint || e.kind == Job::Extra::rusty;
        if (!painting) {
            Job::Extra e;
            e.kind = Job::Extra::paint;
            e.a = int(rnd() * 26.999f);
            if (c.person && !c.person->fav_color.empty())
                for (int k = 0; k < 27; ++k) if (c.person->fav_color == paint_name(k) && rnd() < 0.6f) e.a = k;
            e.pay = 200;
            c.slots["color"] = paint_name(e.a);
            if (add_line(say(lib, st, "smug_paint", c, rnd))) { job.extras.push_back(e); job.fee += e.pay; }
        }
    }
}

float haggle_price(const Job& j) { return j.talk.is_object() ? j.talk.value("offer", j.fee) : j.fee; }

Answer haggle_answer(const Library& lib, State& st, const Job& j, bool accept, const DressInput& in, const Rng& rnd) {
    Ctx c = ctx_for(lib, j, in);
    c.slots["offer"] = "$" + money(haggle_price(j));
    c.slots["fee"] = "$" + money(j.fee);
    Answer a;
    if (accept) { a.text = say(lib, st, "haggle_yes", c, rnd); return a; }
    const std::string mood = job_mood(j);
    const float walk = mood == "shifty" || mood == "smug" ? 0.45f : 0.3f;
    a.walk = rnd() < walk;
    a.text = say(lib, st, a.walk ? "haggle_walk" : "haggle_firm", c, rnd);
    return a;
}

bool call_due(const Job& j, int seconds_on_job) {
    return job_flag(j, "call") && !job_flag(j, "called") && seconds_on_job >= (j.talk.is_object() ? j.talk.value("call_at", 180) : 180);
}

std::string call_text(const Library& lib, State& st, const Job& j, const std::string& wish, float pay, const DressInput& in, const Rng& rnd) {
    Ctx c = ctx_for(lib, j, in);
    c.slots["pay"] = "$" + money(pay);
    std::string s = say(lib, st, "call", c, rnd);
    std::string p = say(lib, st, "call_pay", c, rnd);
    return join_said({s, wish, p});
}

std::vector<std::string> mystery_hints(const Library& lib, State& st, const Job& j, const CarDef& def, const DressInput& in, const Rng& rnd) {
    Ctx c = ctx_for(lib, j, in);
    static const char* regions[4] = {"", "engine", "body", "rgear"};
    const int region = j.talk.is_object() ? std::clamp(j.talk.value("region", 1), 0, 3) : 1;
    c.event = regions[region];
    std::vector<std::string> out;
    std::string h1 = say(lib, st, "mystery_hint1", c, rnd);
    if (!h1.empty()) out.push_back(h1);
    std::vector<std::string> parts;
    for (const auto& r : j.start)
        if (r.type == 0) if (const PartDef* d = def.part(r.subject); d && int(d->region) == region) parts.push_back(d->name);
    if (!parts.empty()) {
        c.slots["part"] = parts[pick(parts.size(), rnd)];
        std::string h2 = say(lib, st, "mystery_hint2", c, rnd);
        if (!h2.empty()) out.push_back(h2);
    }
    return out;
}

int expected_seconds(const Job& j) {
    int parts = 0;
    for (const auto& r : j.start) if (r.type == 0) ++parts;
    int extras = 0;
    for (const auto& e : j.extras) if (e.kind != Job::Extra::deadline) ++extras;
    return 180 + 75 * parts + 120 * extras;
}

PickupResult pickup(const Library& lib, State& st, const Job& j, const Pickup& p, const DressInput& in, const Rng& rnd) {
    PickupResult out;
    Ctx c = ctx_for(lib, j, in);
    const std::string was = job_mood(j);
    const int expect = expected_seconds(j);
    // What they notice (D6).
    bool asked_paint = j.paint >= 0;
    for (const auto& e : j.extras) asked_paint = asked_paint || e.kind == Job::Extra::paint || e.kind == Job::Extra::rusty;
    std::string notice = "none";
    int fav = -1;
    if (c.person && !c.person->fav_color.empty())
        for (int k = 0; k < 27; ++k) if (c.person->fav_color == paint_name(k)) fav = k;
    if (!asked_paint && p.paint_out >= 0 && p.paint_in >= 0 && p.paint_out != p.paint_in)
        notice = p.paint_out == fav ? "paint_fav" : "paint_new";
    else if (p.worn_out < p.worn_in && !asked_paint) notice = "rust";
    else if (!p.holiday_part.empty() && !holiday_part_theme(p.holiday_part).empty()) {  // holiday pick T2
        notice = "holiday_" + holiday_part_theme(p.holiday_part);
        std::string thing = p.holiday_part;
        for (auto& ch : thing) ch = char(std::tolower(static_cast<unsigned char>(ch)));
        c.slots["thing"] = thing;
    } else if (p.upgrades > 0) notice = "upgrade";
    else if (!p.holiday_decal.empty()) {
        notice = "holiday_decal";
        std::string thing = p.holiday_decal;
        for (auto& ch : thing) ch = char(std::tolower(static_cast<unsigned char>(ch)));
        c.slots["thing"] = thing;
    } else if (p.decals > 0) notice = "decal";
    // How it went (B9).
    std::string result = "good";
    if (p.seconds > expect * 2) result = "slow";
    else if (p.worn_out > p.worn_in && !asked_paint) result = "sloppy";
    else if (p.seconds * 10 < expect * 6 || notice == "paint_fav" || (notice == "upgrade" && rnd() < 0.5f)) result = "great";
    if (notice == "paint_new" && rnd() < 0.4f && result == "good") result = "sloppy";  // not everyone likes surprises
    out.result = result;
    // The face at pickup.
    std::string mood = "happy";
    const bool weepy = was == "sad" || was == "crying" || c.slots.count("_follow_sad");  // a job that meant a lot to them
    if (result == "great") {
        if (weepy) mood = "tears";
        else if (notice == "paint_fav" || was == "smug") mood = "starstruck";
        else mood = rnd() < 0.5f ? "excited" : "happy";
        if (was == "sad" && rnd() < 0.3f) mood = "tears";
    } else if (result == "good") {
        mood = was == "smug" ? "smug" : was == "excited" ? "excited" : was == "exhausted" ? "happy" : (rnd() < 0.15f ? "excited" : "happy");
        if (weepy && rnd() < 0.5f) mood = "tears";
    } else if (result == "slow") {
        mood = was == "angry" ? "angry" : was == "panicked" ? "angry" : rnd() < 0.6f ? "unimpressed" : "exhausted";
        if (weepy && rnd() < 0.6f) mood = "crying";  // a sentimental job left far too long
    } else {
        mood = rnd() < 0.6f ? "unimpressed" : "sad";
        if (weepy && rnd() < 0.7f) mood = "crying";  // a sentimental job botched
    }
    if (job_flag(j, "plain") && result != "slow" && result != "sloppy") mood = "happy";
    out.turned_around = was == "angry" && positive_mood(mood);
    out.mood = mood;
    c.result = result;
    c.notice = notice;
    c.mood = mood;
    std::vector<std::string> said;
    const bool legend = j.talk.is_object() && j.talk.value("visitor", std::string()) == "legend";
    if (legend) { said.push_back(say(lib, st, "legend_thank", c, rnd)); out.title = "Legends Mechanic"; }
    else {
        if (notice != "none" && mood != "crying") said.push_back(say(lib, st, "notice", c, rnd));
        if (!(job_flag(j, "plain") && rnd() < 0.5f)) said.push_back(say(lib, st, "thank", c, rnd));
    }
    // Money (B10, D9): an excited customer tips, a bad one pays short or with a check that bounces.
    if (job_flag(j, "bad")) {
        if (rnd() < 0.5f) {
            out.fee_factor = 0.8f + 0.1f * rnd();
            out.note = say(lib, st, "bad_short", c, rnd);
        } else {
            out.fee_factor = 0;
            out.note = say(lib, st, "bad_check", c, rnd);
            st.pending.push_back({"payback", c.person ? c.person->id : std::string(), c.car, st.counter + 2 + int(rnd() * 3.0f), 0, 0});
        }
    } else if ((was == "excited" || mood == "excited" || mood == "starstruck") && (result == "great" || result == "good")) {
        out.fee_factor = 1.1f + 0.05f * float(int(rnd() * 2.0f));
        said.push_back(say(lib, st, "tip", c, rnd));
    }
    out.text = join_said(said);
    if (out.text.empty()) {
        for (const auto& ph : j.phases) if (ph.type == 2) out.text = ph.text;
    }
    // The shop remembers them.
    if (c.person) {
        auto& l = st.people[c.person->id];
        if (l.jobs == 0) l.first = st.counter;
        ++l.jobs;
        l.last = st.counter;
        l.last_car = c.car;
        l.moods.push_back(mood);
        if (l.moods.size() > 12) l.moods.erase(l.moods.begin());
        if (positive_mood(mood)) ++l.happy;
        else ++l.unhappy;
        // Follow-ups (D1, D2) and word of mouth (D7).
        const std::string then = j.talk.is_object() ? j.talk.value("then", std::string()) : std::string();
        if (!then.empty()) {
            const bool grow = then == "grownup";
            const int due = st.counter + (grow ? 40 + int(rnd() * 30.0f) : 3 + int(rnd() * 5.0f));
            st.pending.push_back({then.find(':') != std::string::npos || grow ? then : "same:" + then, c.person->id, c.car, due, due + (grow ? 60 : 20), 0});
            if (grow) st.pending.back().event = "same:grownup";
        }
        if (result == "great" && rnd() < 0.4f) st.pending.push_back({"refer_good", c.person->id, c.car, st.counter + 1, st.counter + 6, 0});
        if ((result == "slow" || result == "sloppy") && rnd() < 0.25f) st.pending.push_back({"refer_bad", c.person->id, c.car, st.counter + 1, st.counter + 6, 0});
    }
    return out;
}

std::optional<Arrival> before_next(const Library& lib, State& st, const DressInput& in, const Rng& rnd) {
    for (size_t i = 0; i < st.pending.size(); ++i) {
        auto& p = st.pending[i];
        if (p.event != "payback" || st.counter < p.due) continue;
        Ctx c;
        c.person = lib.person(p.person);
        if (c.person) c.age = c.person->age;
        c.car = p.car;
        c.noun = in.noun;
        c.when = in.when;
        const float cash = std::round(p.money > 0 ? p.money : 0);
        Arrival a;
        a.title = "Mail";
        a.text = say(lib, st, "payback", c, rnd);
        a.cash = cash;
        st.pending.erase(st.pending.begin() + long(i));
        return a;
    }
    return std::nullopt;
}

std::optional<FindOffer> find_offer(const Library& lib, State& st, const std::vector<const CarInfo*>& pool, const DressInput& in,
                                    const Rng& rnd) {
    if (st.wanted.active() || in.skill < 2 || st.counter - st.last_find < 12 || pool.empty()) return std::nullopt;
    if (rnd() >= 0.06f) return std::nullopt;
    const CarInfo* car = pool[pick(pool.size(), rnd)];
    const Person* who = pick_person(lib, st, vehicle_group(kind_key(*car)), rnd);
    if (!who) return std::nullopt;
    FindOffer f;
    f.car_id = car->id;
    f.car = short_car_name(car->name, car->id);
    f.person = who->id;
    const float value = in.value_of ? in.value_of(car->id) : 1500.0f;
    f.max_price = std::max(300.0f, std::round(value * 1.1f / 50.0f) * 50.0f);
    f.fee = std::max(150.0f, std::round(f.max_price * 0.2f / 25.0f) * 25.0f);
    Ctx c;
    c.person = who;
    c.age = who->age;
    c.car = f.car;
    c.vehicle = vehicle_group(kind_key(*car));
    c.noun = kind_key(*car) == "bike" ? "bike" : "car";
    c.when = in.when;
    c.mood = "excited";
    c.slots["price"] = "$" + money(f.max_price);
    c.slots["fee"] = "$" + money(f.fee);
    fix_family(lib, c, rnd);
    f.text = say(lib, st, "find_ask", c, rnd);
    st.last_find = st.counter;
    if (f.text.empty()) return std::nullopt;
    return f;
}

std::optional<PileAsk> pile_ask(const Library& lib, State& st, const std::vector<PileItem>& items, const When& when, const Rng& rnd) {
    if (st.counter - st.last_pile < 3) return std::nullopt;  // not more than once every few jobs
    std::vector<int> can;
    for (size_t i = 0; i < items.size(); ++i)
        if (!items[i].keep && items[i].worth > 0 && !items[i].part.empty()) can.push_back(int(i));
    if (can.empty()) return std::nullopt;
    const int at = can[pick(can.size(), rnd)];
    const PileItem& it = items[size_t(at)];
    const std::string group = it.vehicle.empty() ? "car" : it.vehicle;
    const Person* who = pick_person(lib, st, group, rnd);
    if (!who) return std::nullopt;
    PileAsk a;
    a.index = at;
    a.person = who->id;
    a.price = std::max(5.0f, std::round(it.worth * (0.8f + 0.15f * rnd()) / 5.0f) * 5.0f);
    Ctx c;
    c.person = who;
    c.age = who->age;
    c.vehicle = group;
    c.noun = group == "bike" ? "bike" : "car";
    c.when = when;
    c.mood = "excited";
    c.slots["part"] = it.part;
    c.slots["price"] = "$" + money(a.price);
    fix_family(lib, c, rnd);
    a.text = say(lib, st, "pile_ask", c, rnd);
    if (a.text.empty()) return std::nullopt;
    c.mood = "happy";
    a.sold = say(lib, st, "pile_sold", c, rnd);
    c.mood = "neutral";
    a.kept = say(lib, st, "pile_kept", c, rnd);
    st.last_pile = st.counter;
    return a;
}

int trade_regard(const State& st, const Job& j) {
    const std::string mood = job_mood(j);
    if (mood == "angry" || mood == "unimpressed" || mood == "grumpy") return -1;
    auto it = st.people.find(job_person(j));
    return it != st.people.end() && it->second.jobs >= 3 ? 1 : 0;
}

int regular_jobs(const State& st, const Job& j) {
    auto it = st.people.find(job_person(j));
    return it != st.people.end() ? it->second.jobs : 0;
}

ChassisLines chassis_lines(const Library& lib, State& st, const Job& j, const DressInput& in, const std::string& car, const Rng& rnd) {
    ChassisLines l;
    Ctx c = ctx_for(lib, j, in);
    if (!c.person) return l;
    c.slots["car"] = car;
    l.ask = say(lib, st, "chassis_ask", c, rnd);
    l.took = say(lib, st, "chassis_took", c, rnd);
    return l;
}

TradeLines trade_lines(const Library& lib, State& st, const Job& j, const DressInput& in, const std::string& part,
                       const std::string& fits, const std::string& mood, const Rng& rnd) {
    TradeLines t;
    Ctx c = ctx_for(lib, j, in);
    if (!c.person) return t;
    c.slots["part"] = part;
    c.slots["fits"] = fits;
    c.mood = mood.empty() ? c.mood : mood;
    t.ask = say(lib, st, fits.empty() ? "trade_ask_goods" : "trade_ask", c, rnd);  // goods: decals or a color, no vehicle
    t.took = say(lib, st, "trade_took", c, rnd);
    t.cash = say(lib, st, "trade_cash", c, rnd);
    return t;
}

std::string haggle_trade_line(const Library& lib, State& st, const Job& j, const DressInput& in, const std::string& part,
                              const std::string& fits, float offer, const Rng& rnd) {
    Ctx c = ctx_for(lib, j, in);
    if (!c.person) return "";
    c.slots["part"] = part;
    c.slots["fits"] = fits;
    c.slots["offer"] = "$" + money(offer);
    c.slots["fee"] = "$" + money(j.fee);
    return say(lib, st, fits.empty() ? "haggle_trade_goods" : "haggle_trade", c, rnd);
}

SwapLines pile_swap_line(const Library& lib, State& st, const std::string& person, const std::string& part, const std::string& fits,
                         const std::string& mine, const Rng& rnd) {
    Ctx c;
    c.person = lib.person(person);
    if (!c.person) return {};
    c.age = c.person->age;
    c.slots["part"] = part;
    c.slots["fits"] = fits;
    c.slots["mine"] = mine;
    SwapLines l;
    l.ask = say(lib, st, fits.empty() ? "pile_swap_goods" : "pile_swap", c, rnd);
    l.took = say(lib, st, "pile_swap_took", c, rnd);
    return l;
}

void accept_find(State& st, const FindOffer& f) {
    st.wanted.car_id = f.car_id;
    st.wanted.car = f.car;
    st.wanted.person = f.person;
    st.wanted.max_price = f.max_price;
    st.wanted.fee = f.fee;
    st.wanted.until = st.counter + 15;
}

namespace {
Ctx wanted_ctx(const Library& lib, const State& st, const DressInput& in) {
    Ctx c;
    c.person = lib.person(st.wanted.person);
    if (c.person) c.age = c.person->age;
    c.car = st.wanted.car;
    c.noun = in.noun;
    c.when = in.when;
    c.slots["price"] = "$" + money(st.wanted.max_price);
    c.slots["fee"] = "$" + money(st.wanted.fee);
    c.slots["pay"] = "$" + money(st.wanted.max_price + st.wanted.fee);
    return c;
}
}  // namespace

std::string find_handover_text(const Library& lib, State& st, const DressInput& in, const Rng& rnd) {
    Ctx c = wanted_ctx(lib, st, in);
    c.mood = "excited";
    return say(lib, st, "find_done", c, rnd);
}

std::string find_expired_text(const Library& lib, State& st, const DressInput& in, const Rng& rnd) {
    Ctx c = wanted_ctx(lib, st, in);
    c.mood = "unimpressed";
    std::string s = say(lib, st, "find_expired", c, rnd);
    st.wanted = Wanted{};
    return s;
}

std::string visitor_due(const State& st, const When& w, int skill, const Rng& rnd) {
    const std::string h = w.holiday();
    if (!h.empty() && h != "christmas" && holiday_mode() == HolidayMode::full && !st.holidays_done.count(h + "-" + std::to_string(w.year)) &&
        skill >= 1 && rnd() < (h == "groundhog" ? 0.6f : 0.35f))
        return h;
    if (!st.legend_done && skill >= 3 && st.counter >= 40 && rnd() < 1.0f / 30.0f) return "legend";
    return {};
}

std::vector<int> visitor_cars(const std::string& v) {
    if (v == "halloween") return {23, 6, 31};
    if (v == "july4") return {8, 4, 60};
    if (v == "valentine") return {20, 4, 33};
    if (v == "thanksgiving") return {23, 8, 37};
    if (v == "newyear") return {4, 20, 33};
    if (v == "stpatrick") return {4, 21, 33};
    if (v == "easter") return {88, 23, 31};
    if (v == "mothersday") return {31, 20, 33};
    if (v == "fathersday") return {8, 37, 60};
    if (v == "legend") return {127};
    return {};
}

bool dress_visitor(const Library& lib, State& st, Job& job, const std::string& visitor, const DressInput& in, const Rng& rnd) {
    if (!dress_job(lib, st, job, in, rnd)) return false;
    auto& t = talk_of(job);
    for (const char* k : {"haggle", "bad", "mystery", "rush", "plain", "follow", "then"}) t.erase(k);
    Ctx c = ctx_for(lib, job, in);
    std::string line;
    if (visitor == "legend") {
        const Person* racer = nullptr;
        for (const auto& p : lib.cast) if (p.has_role("legend")) racer = &p;
        if (!racer) for (const auto& p : lib.cast) if (p.has_role("racer")) racer = &p;
        if (racer) { c.person = racer; c.age = racer->age; t["person"] = racer->id; t["age"] = age_name(racer->age); }
        c.mood = "smug";
        line = say(lib, st, "legend", c, rnd);
        job.fee = std::round(job.fee * 2.5f);
        st.legend_done = true;
    } else {
        c.mood = rnd() < 0.6f ? "excited" : "worried";
        c.event = visitor;
        if (visitor == "groundhog") {  // Weather Wally, the TV weatherman, living the same day twice
            for (const auto& p : lib.cast)
                if (p.has_role("weatherman")) { c.person = &p; c.age = p.age; t["person"] = p.id; t["age"] = age_name(p.age); }
            c.mood = "excited";
        }
        line = say(lib, st, "holiday", c, rnd);
        job.fee = std::round(job.fee * 1.5f);
        static const std::map<std::string, std::vector<std::string>> colors = {
            {"halloween", {"Black", "Safety Orange", "Plum"}}, {"july4", {"Royal Blue", "Brick Red", "White"}},
            {"valentine", {"Raspberry", "Dusty Rose", "Brick Red"}}, {"thanksgiving", {"Oxblood", "Safety Orange", "Olive Drab"}},
            {"newyear", {"Black", "White", "Midnight Blue"}}, {"stpatrick", {"Kelly Green", "Forest Green", "Lime"}},
            {"easter", {"Lilac", "Mint", "Canary Yellow", "Ice Blue"}}, {"mothersday", {"Dusty Rose", "Orchid", "Lilac"}},
            {"fathersday", {"Midnight Blue", "Forest Green", "Gunmetal Gray"}}};
        if (auto it = colors.find(visitor); it != colors.end()) {
            const std::string want = it->second[pick(it->second.size(), rnd)];
            for (int k = 0; k < 27; ++k) if (want == paint_name(k) || (want == "Gunmetal Gray" && paint_name(k) == "Gunmetal Grey")) job.paint = k;
        }
        st.holidays_done.insert(visitor + "-" + std::to_string(in.when.year));
    }
    if (line.empty()) return false;
    t["visitor"] = visitor;
    t["mood"] = c.mood;
    std::string damage;
    for (const auto& ph : job.phases) if (ph.type == 1) { damage = ph.text; break; }
    std::string request = join_said({line, damage});
    for (auto& ph : job.phases) if (ph.type == 0) { ph.text = request; break; }
    if (in.pack && c.person) {
        job.images.resize(2);
        job.images[0] = portrait(*c.person, c.mood, *in.pack);
        job.images[1] = portrait(*c.person, "happy", *in.pack);
    }
    if (visitor == "groundhog") st.again = job_to_json(job);  // tomorrow is today: the very same job comes in next
    return true;
}

std::optional<Job> groundhog_again(State& st) {
    if (!st.again.is_object()) return std::nullopt;
    auto j = job_from_json(st.again);
    st.again = nullptr;
    if (j) talk_of(*j)["again"] = true;
    return j;
}

std::vector<Met> met_people(const Library& lib, const State& st) {
    std::vector<Met> out;
    for (const auto& [id, l] : st.people)
        if (const Person* p = lib.person(id); p && l.jobs > 0) out.push_back({p, l});
    std::sort(out.begin(), out.end(), [](const Met& a, const Met& b) { return a.log.last > b.log.last; });
    return out;
}

// ---- C8: the checker ----

namespace {

bool has_word(const std::string& text, const std::string& word) {
    const std::string t = lower(text);
    for (size_t p = 0; (p = t.find(word, p)) != std::string::npos; ++p) {
        const bool a = p == 0 || !std::isalnum(static_cast<unsigned char>(t[p - 1]));
        const bool b = p + word.size() >= t.size() || !std::isalnum(static_cast<unsigned char>(t[p + word.size()]));
        if (a && b) return true;
    }
    return false;
}

}  // namespace

std::vector<std::string> slots_in(const std::string& text) {
    std::vector<std::string> out;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '{') continue;
        size_t j = i + 1;
        while (j < text.size() && (std::isalnum(static_cast<unsigned char>(text[j])) || text[j] == '_')) ++j;
        if (j < text.size() && text[j] == '}' && j > i + 1) out.push_back(lower(text.substr(i + 1, j - i - 1)));
    }
    return out;
}

namespace {
}  // namespace

std::vector<std::string> check_library(const Library& lib) {
    std::vector<std::string> bad;
    const auto& ages = slot_ages();
    const std::vector<Age> every = {Age::teen, Age::young, Age::adult, Age::senior};
    // Words a whole age group can't say (C1, C2).
    const std::map<Age, std::vector<std::string>> never = {
        {Age::teen, {"my kid", "my kids", "my son", "my daughter", "my wife", "my husband", "my grandson", "my granddaughter",
                     "grandkid", "grandkids", "my grandkids", "my mortgage", "my retirement", "retired", "my employees", "my teenager",
                     "my late husband", "my late wife", "back in my day", "when I was your age", "my ex-wife", "my ex-husband",
                     "my office", "my commute", "the kids", "my boy", "my girl", "our kids"}},
        {Age::young, {"grandkid", "grandkids", "my grandson", "my granddaughter", "my retirement", "retired", "back in my day",
                      "my teenager", "my late husband", "my late wife", "when I was your age"}},
        {Age::adult, {"my grandson", "my granddaughter", "grandkid", "grandkids", "before my dad finds out", "before my mom finds out",
                      "homework", "prom", "my learner's permit", "detention", "my allowance", "grounded"}},
        {Age::senior, {"before my dad finds out", "before my mom finds out", "my parents", "homework", "prom", "my learner's permit",
                       "detention", "my allowance", "grounded", "my mom", "my dad", "my folks", "my first car"}},
    };
    // E3: cheeky, never crude.
    const std::vector<std::string> rude = {"damn", "hell", "crap", "sucks", "pissed", "sexy", "kill", "drunk", "beer", "booze",
                                           "gun", "stupid", "idiot", "shut up", "butt", "jerk", "dumb", "hate you", "god"};
    const std::vector<std::string> vehicle_words = {"car", "cars", "bike", "bikes", "motorcycle", "motorbike", "quad", "quads",
                                                    "atv", "kart", "truck", "scooter", "chopper", "rig", "semi", "camper", "rv", "trailer", "motorhome"};
    std::set<std::pair<std::string, std::string>> dup;
    for (const auto& [cat, lines] : lib.cats) {
        for (const auto& l : lines) {
            const std::string at = l.file + ":" + std::to_string(l.line_no) + ": ";
            if (!dup.insert({cat, l.text}).second) bad.push_back(at + "same line twice in @" + cat);
            std::vector<Age> allowed = every;
            if (auto it = l.filter.find("age"); it != l.filter.end()) {
                allowed.clear();
                for (const auto& a : it->second) {
                    if (auto x = age_from(a)) allowed.push_back(*x);
                    else bad.push_back(at + "unknown age '" + a + "'");
                }
            }
            for (const char* k : {"mood", "was"})
                if (auto it = l.filter.find(k); it != l.filter.end())
                    for (const auto& m : it->second) if (!contains(moods(), m)) bad.push_back(at + "unknown mood '" + m + "'");
            if (auto it = l.filter.find("vehicle"); it != l.filter.end())
                for (const auto& v : it->second) if (v != "car" && v != "bike" && v != "offroad" && v != "rig" && v != "camper") bad.push_back(at + "unknown vehicle '" + v + "'");
            for (const auto& s : slots_in(l.text)) {
                auto it = ages.find(s);
                if (it == ages.end()) {
                    if (!lib.pools.count(s)) bad.push_back(at + "unknown slot {" + s + "}");
                    continue;
                }
                for (Age a : allowed)
                    if (!contains(std::vector<std::string>{}, "") && std::find(it->second.begin(), it->second.end(), a) == it->second.end())
                        bad.push_back(at + "{" + s + "} can't be said by a " + age_name(a) + " (add age=...)");
            }
            for (Age a : allowed)
                for (const auto& w : never.at(a))
                    if (has_word(l.text, lower(w))) bad.push_back(at + "a " + std::string(age_name(a)) + " can't say '" + w + "' (add age=...)");
            for (const auto& w : rude) if (has_word(l.text, w)) bad.push_back(at + "not family-friendly: '" + w + "'");
            // C4: a line for every vehicle says {vehicle} or {car}, never "car" or "bike" itself.
            auto vf = l.filter.find("vehicle");
            std::string plain;  // the text without {slots} and {a|b} braces' insides kept
            for (char ch : l.text) if (ch != '{' && ch != '}') plain += ch;
            for (const char* ph : {"car wash", "car show", "car club", "car alarm", "car seat", "bike rack"})  // places, not vehicles
                for (size_t p; (p = lower(plain).find(ph)) != std::string::npos;) plain.erase(p, std::strlen(ph));
            for (const auto& w : vehicle_words) {
                if (!has_word(plain, w)) continue;
                bool ok = false;
                if (vf != l.filter.end()) {
                    const bool car_only = vf->second.size() == 1 && vf->second[0] == "car";
                    const bool bike_only = vf->second.size() == 1 && vf->second[0] == "bike";
                    const bool off_only = vf->second.size() == 1 && vf->second[0] == "offroad";
                    if (car_only && (w == "car" || w == "cars" || w == "truck")) ok = true;
                    if (bike_only && (w == "bike" || w == "bikes" || w == "motorcycle" || w == "motorbike" || w == "chopper" || w == "scooter")) ok = true;
                    if (off_only && (w == "quad" || w == "quads" || w == "atv" || w == "kart")) ok = true;
                    const bool rig_only = vf->second.size() == 1 && vf->second[0] == "rig";
                    const bool camper_only = vf->second.size() == 1 && vf->second[0] == "camper";
                    if (rig_only && (w == "rig" || w == "semi" || w == "truck" || w == "trailer")) ok = true;
                    if (camper_only && (w == "camper" || w == "rv" || w == "trailer" || w == "motorhome")) ok = true;
                }
                if (slots_in(l.text).size() && (w == "car" || w == "vehicle")) {
                    // "{car}" itself is fine: only bare words count (plain has the braces stripped, so recheck)
                    std::string bare = l.text;
                    for (size_t p; (p = bare.find("{car}")) != std::string::npos;) bare.erase(p, 5);
                    for (size_t p; (p = bare.find("{Car}")) != std::string::npos;) bare.erase(p, 5);
                    if (!has_word(bare, w)) ok = true;
                }
                if (!ok) bad.push_back(at + "says '" + w + "' without a vehicle= filter that fits (use {vehicle} or {car})");
            }
            // Box length: filled with long values it must still fit beside the damage text.
            if (l.text.size() > 150) bad.push_back(at + "too long (" + std::to_string(l.text.size()) + " characters, 150 max)");
            const char last = l.text.empty() ? ' ' : l.text.back();
            if (last != '.' && last != '!' && last != '?' && last != '"' && last != ')') bad.push_back(at + "doesn't end a sentence");
            if (l.text.find("  ") != std::string::npos) bad.push_back(at + "double space");
            for (const char* nm : {"my {friend}", "My {friend}", "my {referrer}", "a {friend}", "the {friend}"})  // names, not people words
                if (l.text.find(nm) != std::string::npos) bad.push_back(at + "\"" + nm + "\": {friend} is a name");
            if (l.text.find('\'') != std::string::npos && false) bad.push_back(at + "apostrophe");
            if (!l.then.empty() && cat != "story" && cat != "follow" && cat != "twist") bad.push_back(at + "then= only works on @story, @twist and @follow lines");
            // H: lines that only make sense for a vehicle of some age say which eras they're for.
            {
                auto ef = l.filter.find("era");
                const bool old_ok = ef == l.filter.end() || contains(ef->second, "antique") || contains(ef->second, "classic");
                const bool new_ok = ef == l.filter.end() || contains(ef->second, "modern") || contains(ef->second, "older");
                for (const char* ph : {"bought it new", "bought it brand new", "drove it off the lot", "off the showroom", "still under warranty", "the warranty"})
                    if (old_ok && has_word(l.text, ph)) bad.push_back(at + "'" + ph + "' can't be said about an old vehicle (add era=older,modern)");
                for (const char* ph : {"great-grandpa", "great-grandma", "antique", "older than me", "older than my"})
                    if (new_ok && has_word(l.text, ph)) bad.push_back(at + "'" + ph + "' can't be said about a new vehicle (add era=antique,classic)");
            }
            for (const auto& [k, vals] : l.filter) {
                if (k == "class") for (const auto& v : vals) if (!contains(vehicle_classes(), v)) bad.push_back(at + "unknown class '" + v + "'");
                if (k == "era") for (const auto& v : vals) if (v != "antique" && v != "classic" && v != "older" && v != "modern") bad.push_back(at + "unknown era '" + v + "'");
            }
        }
    }
    // Every follow-up a story line starts has lines to say.
    std::set<std::string> events;
    for (const auto& l : lib.lines("follow"))
        if (auto it = l.filter.find("event"); it != l.filter.end()) for (const auto& e : it->second) events.insert(e);
    for (const auto& cat : {"story", "follow", "twist"})
        for (const auto& l : lib.lines(cat)) {
            if (l.then.empty()) continue;
            const std::string ev = l.then.substr(l.then.find(':') == std::string::npos ? 0 : l.then.find(':') + 1);
            if (!events.count(ev)) bad.push_back(l.file + ":" + std::to_string(l.line_no) + ": then=" + l.then + " has no @follow event=" + ev + " lines");
        }
    return bad;
}

Ctx job_ctx(const Library& lib, const Job& j, const DressInput& in) { return ctx_for(lib, j, in); }

}  // namespace gh::talk
