#include "haul.h"

#include "cardef.h"
#include "crew.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace gh::haul {

namespace {

struct TypeRow { const char* key; const char* label; std::vector<const char*> cargo; };
const std::vector<TypeRow>& types() {
    static const std::vector<TypeRow> t = {
        {"van", "Dry van", {"Paper towels", "Boxed shoes", "Canned soup", "Cat litter", "Lawn chairs", "Office paper", "Bottled water", "Car batteries"}},
        {"reefer", "Reefer", {"Frozen peas", "Fresh lettuce", "Ice cream", "Apples", "Cheese", "Frozen pizza"}},
        {"flatbed", "Flatbed", {"Steel coils", "Lumber", "Pipe", "Roof trusses", "Rebar", "Brick pallets"}},
        {"step", "Step deck", {"A small tractor", "Hay balers", "A forklift", "Tall crates"}},
        {"lowboy", "Lowboy", {"A bulldozer", "An excavator", "A road grader", "A transformer"}},
        {"tanker", "Tanker", {"Gasoline", "Diesel", "Heating oil", "Milk", "Corn syrup"}},
        {"bulk", "Dry bulk", {"Cement", "Flour", "Plastic pellets", "Lime"}},
        {"car", "Car hauler", {"New pickups", "Auction cars", "Rental cars", "Used sedans"}},
        {"livestock", "Livestock", {"Cattle", "Hogs", "Sheep"}},
        {"dump", "End dump", {"Gravel", "Sand", "Asphalt millings", "Topsoil"}},
        {"hopper", "Grain hopper", {"Corn", "Soybeans", "Wheat", "Feed"}},
    };
    return t;
}
const char* kTowns[] = {"Millbrook", "Cedar Falls", "Red Oak", "Fairview", "Granite City", "Willow Creek", "Dry Gulch",
                        "Port Ellis", "Harlan", "Bay Ridge", "Sandy Flats", "North Fork", "Iron Hill", "Lakeview"};
constexpr int kTownCount = int(sizeof kTowns / sizeof kTowns[0]);

// folder -> type (the 13 trailers; a new one needs a row)
const std::map<std::string, std::string>& folders() {
    static const std::map<std::string, std::string> f = {
        {"wabash_dry_van", "van"}, {"utility_reefer", "reefer"}, {"fontaine_flatbed", "flatbed"},
        {"transcraft_step_deck", "step"}, {"trail_king_lowboy", "lowboy"}, {"heil_fuel_tanker", "tanker"},
        {"cottrell_car_hauler", "car"}, {"wilson_livestock", "livestock"}, {"mac_end_dump", "dump"},
        {"fruehauf_40ft_van", "van"}, {"timpte_hopper", "hopper"}, {"dry_bulk_tanker", "bulk"}, {"pup_trailer", "van"}};
    return f;
}

nlohmann::json& state(Mechanic& m) {
    if (!m.haul.is_object()) m.haul = nlohmann::json::object();
    return m.haul;
}
const nlohmann::json& cstate(const Mechanic& m) {
    static const nlohmann::json empty = nlohmann::json::object();
    return m.haul.is_object() ? m.haul : empty;
}
const Staff* find_staff(const Mechanic& m, const std::string& id) {
    for (const auto& s : m.staff) if (s.id == id) return &s;
    return nullptr;
}
Staff* find_staff(Mechanic& m, const std::string& id) {
    for (auto& s : m.staff) if (s.id == id) return &s;
    return nullptr;
}
// C5/G2: a fleet load done on time (their next semi comes to your shop) or not (twice and the contract ends).
// Returns a sentence to add to the news, starting with a space.
std::string fleet_mark(Mechanic& m, const std::string& client, bool on_time) {
    auto& f = state(m)["fleet"];
    if (!f.is_array()) return "";
    for (size_t i = 0; i < f.size(); ++i) {
        if (!f[i].is_object() || f[i].value("name", "") != client) continue;
        if (on_time) {
            f[i]["on_time"] = f[i].value("on_time", 0) + 1;
            auto& jobs = state(m)["fleet_jobs"];
            if (!jobs.is_array()) jobs = nlohmann::json::array();
            if (jobs.size() < 3) jobs.push_back(client);
            return " " + client + " will send one of their trucks to the shop.";
        }
        const int missed = f[i].value("missed", 0) + 1;
        if (missed >= 2) {
            f.erase(i);
            return " " + client + " has ended their contract.";
        }
        f[i]["missed"] = missed;
        return " " + client + " is not happy about it.";
    }
    return "";
}
std::string lower_first(std::string s) {  // "Canned soup" in the middle of a sentence
    if (!s.empty() && s[0] >= 'A' && s[0] <= 'Z' && !(s.size() > 1 && s[1] >= 'A' && s[1] <= 'Z')) s[0] = char(s[0] - 'A' + 'a');
    return s;
}
// the rig a driver is assigned to, as its career number text ("0" none)
std::string driver_rig_key(const Mechanic& m, const std::string& id) {
    const auto& s = m.haul.is_object() ? m.haul : nlohmann::json::object();
    if (s.contains("assign") && s["assign"].is_object())
        for (auto it = s["assign"].begin(); it != s["assign"].end(); ++it)
            if (it.value() == id) return it.key();
    return "0";
}
int pick(const Rng& rnd, int n) { return std::clamp(int(rnd() * float(n)), 0, n - 1); }

}  // namespace

std::string trailer_type(const std::string& folder) {
    auto it = folders().find(folder);
    return it == folders().end() ? "" : it->second;
}

bool takes(const std::string& trailer, const std::string& load) {
    if (trailer.empty()) return false;
    if (trailer == "any") return true;                         // the shipper's own trailer (no trailer of yours)
    if (trailer == load) return true;
    if (trailer == "reefer" && load == "van") return true;     // a reefer runs dry freight with the unit off
    if (trailer == "step" && load == "flatbed") return true;   // a step deck carries flatbed loads
    if (trailer == "lowboy" && load == "step") return true;    // a lowboy carries step deck loads
    return false;
}

std::string type_label(const std::string& type) {
    for (const auto& t : types()) if (type == t.key) return t.label;
    return type;
}

const char* run_label(Run r) { return r == Run::short_run ? "Short" : r == Run::medium ? "Medium" : "Long"; }

nlohmann::json Load::to_json() const {
    return {{"id", id}, {"cargo", cargo}, {"type", type}, {"from", from}, {"to", to}, {"run", int(run)},
            {"days", days}, {"pay", pay}, {"kind", kind}, {"until", until}, {"client", client}};
}
Load Load::from_json(const nlohmann::json& j) {
    Load l;
    l.id = j.value("id", 0); l.cargo = j.value("cargo", ""); l.type = j.value("type", "");
    l.from = j.value("from", ""); l.to = j.value("to", "");
    l.run = Run(std::clamp(j.value("run", 0), 0, 2)); l.days = std::max(1, j.value("days", 1));
    l.pay = j.value("pay", 0.0f); l.kind = j.value("kind", ""); l.until = j.value("until", 0);
    l.client = j.value("client", "");
    return l;
}
nlohmann::json Trip::to_json() const {
    return {{"driver", driver}, {"rig", rig}, {"trailer", trailer}, {"load", load.to_json()}, {"left", left},
            {"due", due}, {"late", late}, {"wear", wear}, {"broke_down", broke_down}};
}
Trip Trip::from_json(const nlohmann::json& j) {
    Trip t;
    t.driver = j.value("driver", ""); t.rig = j.value("rig", 0); t.trailer = j.value("trailer", 0);
    if (j.contains("load")) t.load = Load::from_json(j["load"]);
    t.left = j.value("left", 0); t.due = j.value("due", 0); t.late = j.value("late", 0);
    t.wear = j.value("wear", 0.0f); t.broke_down = j.value("broke_down", false);
    return t;
}

std::vector<Load> board(const Mechanic& m) {
    std::vector<Load> out;
    const auto& s = cstate(m);
    if (s.contains("board") && s["board"].is_array()) for (const auto& j : s["board"]) out.push_back(Load::from_json(j));
    return out;
}
void set_board(Mechanic& m, const std::vector<Load>& b) {
    auto a = nlohmann::json::array();
    for (const auto& l : b) a.push_back(l.to_json());
    state(m)["board"] = a;
}
std::vector<Trip> trips(const Mechanic& m) {
    std::vector<Trip> out;
    const auto& s = cstate(m);
    if (s.contains("trips") && s["trips"].is_array()) for (const auto& j : s["trips"]) out.push_back(Trip::from_json(j));
    return out;
}
void set_trips(Mechanic& m, const std::vector<Trip>& t) {
    auto a = nlohmann::json::array();
    for (const auto& x : t) a.push_back(x.to_json());
    state(m)["trips"] = a;
}
bool on_road(const Mechanic& m, int cn) {
    if (cn <= 0) return false;
    for (const auto& t : trips(m)) if (t.rig == cn || t.trailer == cn) return true;
    return false;
}

// F6 (economy audit): also before Chapter 5, as soon as the shop has a Heavy Bay and a semi of its own.
bool open(const Mechanic& m) {
    if (m.chapter5_opened || m.sandbox) return true;
    if (std::find(m.unlocks.begin(), m.unlocks.end(), "equip:heavy_bay") == m.unlocks.end()) return false;
    return std::any_of(m.cars.begin(), m.cars.end(), [](const OwnedCar& c) { return !c.job_car && c.car_id >= kFirstRigId && c.car_id < 800; });  // semis 750-799
}
int max_out(const Mechanic&, int heavy_bays) { return std::max(1, heavy_bays); }
bool player_picks(const Mechanic& m) { return cstate(m).value("player_picks", false); }
void set_player_picks(Mechanic& m, bool on) { state(m)["player_picks"] = on; }

void daily_board(Mechanic& m, int day, int month, const Rng& rnd, const std::vector<std::string>& fleet) {
    std::vector<Load> b = board(m);
    for (const Load& l : b)  // a fleet load nobody took counts against the contract
        if (l.until < day && l.kind == "fleet" && !l.client.empty()) fleet_mark(m, l.client, false);
    b.erase(std::remove_if(b.begin(), b.end(), [&](const Load& l) { return l.until < day; }), b.end());
    int next = cstate(m).value("next_load", 1);
    const int n = b.size() >= 12 ? 0 : pick(rnd, 4);  // 0-3 new loads, never more than 12 waiting
    for (int k = 0; k < n; ++k) {
        const TypeRow& t = types()[size_t(pick(rnd, int(types().size())))];
        Load l;
        l.id = next++;
        l.type = t.key;
        l.cargo = t.cargo[size_t(pick(rnd, int(t.cargo.size())))];
        const int a = pick(rnd, kTownCount);
        l.from = kTowns[a];
        l.to = kTowns[(a + 1 + pick(rnd, kTownCount - 1)) % kTownCount];
        const float r = rnd();
        l.run = r < 0.45f ? Run::short_run : r < 0.8f ? Run::medium : Run::long_run;
        l.days = l.run == Run::short_run ? 1 : l.run == Run::medium ? 2 + pick(rnd, 2) : 4 + pick(rnd, 2);
        // gross so the shop nets about $1k / $2k / $3k with a fair driver (C2)
        const float net = l.run == Run::short_run ? 1000.0f : l.run == Run::medium ? 2000.0f : 3000.0f;
        l.pay = std::round((net * 1.75f + 150.0f * float(l.days)) * (0.9f + 0.2f * rnd()) / 25.0f) * 25.0f;
        const float roll = rnd();
        if (roll < 0.08f) { l.kind = "rush"; l.days = std::max(1, l.days - 1); }
        else if (roll < 0.14f && (t.key == std::string("car") || t.key == std::string("van"))) { l.kind = "fragile"; l.pay *= 1.3f; l.cargo = t.key == std::string("car") ? "An antique car" : "Plate glass"; }
        if (month == 12 && rnd() < 0.25f && (t.key == std::string("van") || t.key == std::string("flatbed"))) {
            l.kind = "holiday"; l.cargo = t.key == std::string("flatbed") ? "Christmas trees" : "Toys";
        } else if (month == 7 && rnd() < 0.2f && t.key == std::string("van")) { l.kind = "holiday"; l.cargo = "Fireworks"; }
        l.until = day + 2 + pick(rnd, 3);
        b.push_back(l);
    }
    // fleet contracts (C5): one standing load a week each, on their day
    const std::vector<std::string> signed_up = fleet.empty() ? haul::fleet(m) : fleet;
    for (size_t f = 0; f < signed_up.size(); ++f)
        if ((day + int(f)) % 7 == 0) {
            Load l;
            l.id = next++; l.type = "van"; l.cargo = "Parts for " + signed_up[f]; l.kind = "fleet"; l.client = signed_up[f];
            l.from = kTowns[f % kTownCount]; l.to = kTowns[(f + 5) % kTownCount];
            for (const auto& c : fleet_roster())
                if (signed_up[f] == c.name) { l.type = c.type; l.cargo = c.cargo; l.from = c.town; }
            if (l.to == l.from) l.to = kTowns[(f + 7) % kTownCount];
            l.run = Run::medium; l.days = 2; l.pay = 3900; l.until = day + 3;
            b.push_back(l);
        }
    // B5: drivers who left to run their own rig now and then pass a load your way
    if (const auto& s = cstate(m); s.contains("owner_ops") && s["owner_ops"].is_array() && !s["owner_ops"].empty() && b.size() < 12 && rnd() < 0.1f) {
        const auto& who = s["owner_ops"][size_t(pick(rnd, int(s["owner_ops"].size())))];
        Load l;
        l.id = next++; l.type = "van"; l.kind = "friend";
        l.cargo = "Overflow freight from " + who.get<std::string>();
        const int a = pick(rnd, kTownCount);
        l.from = kTowns[a]; l.to = kTowns[(a + 3) % kTownCount];
        l.run = Run::medium; l.days = 2; l.pay = 4100; l.until = day + 3;
        b.push_back(l);
    }
    state(m)["next_load"] = next;
    set_board(m, b);
}

Money money(const Load& l, const Staff& d, float fuel_cut, bool on_time) {
    Money o;
    o.gross = l.pay;
    if (l.kind == "rush") o.gross = on_time ? l.pay * 2 : l.pay * 0.8f;
    o.fuel = 150.0f * float(l.days) * (1.0f - std::clamp(fuel_cut, 0.0f, 0.3f));
    o.driver = d.base_pay + d.share * o.gross;
    o.yours = o.gross - o.fuel - o.driver;
    return o;
}

int best_load(const std::vector<Load>& b, const std::string& trailer, bool sleeper) {
    int best = -1;
    float score = -1;
    for (size_t i = 0; i < b.size(); ++i) {
        if (!takes(trailer, b[i].type)) continue;
        if (b[i].run == Run::long_run && !sleeper) continue;  // D4: the longest runs need a sleeper cab
        const float s = b[i].pay / float(b[i].days) + (b[i].kind == "fleet" ? 400.0f : 0.0f);
        if (s > score) { score = s; best = int(i); }
    }
    return best;
}

bool start(Mechanic& m, const std::string& driver, int rig, int trailer, int load_id, int d) {
    auto t = trips(m);
    for (const auto& x : t) if (x.driver == driver || x.rig == rig || (trailer > 0 && x.trailer == trailer)) return false;
    auto b = board(m);
    auto it = std::find_if(b.begin(), b.end(), [&](const Load& l) { return l.id == load_id; });
    if (it == b.end() || !find_staff(m, driver)) return false;
    Trip tr;
    tr.driver = driver; tr.rig = rig; tr.trailer = trailer; tr.load = *it;
    tr.left = d; tr.due = d + it->days;
    if (trailer == 0) tr.load.pay = std::round(tr.load.pay * 0.8f / 25.0f) * 25.0f;  // the shipper's trailer: they keep a cut
    if (const float dp = dispatch_pay(m); dp != 0) tr.load.pay = std::round(tr.load.pay * (1.0f + dp) / 25.0f) * 25.0f;
    b.erase(it);
    t.push_back(tr);
    state(m)["first_done"] = true;  // A3 is over once a driver has run a load
    set_board(m, b);
    set_trips(m, t);
    return true;
}

std::vector<Event> day(Mechanic& m, int d, const Rng& rnd, const std::function<float(int)>& condition,
                       const std::function<bool(int)>& lights_ok, const std::function<float(int)>& fuel_cut) {
    std::vector<Event> out;
    // skipped check-ins: the driver answers for you (their first choice, the sensible one)
    for (auto& s : m.staff)
        if (s.role == StaffRole::driver)
            for (const auto& e : staff::expire(s, d)) {
                Event ev = settle(m, s.id, e, rnd);
                ev.text = s.name + " didn't hear back and decided: " + ev.text;
                out.push_back(ev);
            }
    // parked rigs and trailers lose a little grime each day (rain)
    {
        auto& dirt = state(m)["dirt"];
        if (dirt.is_object())
            for (auto it = dirt.begin(); it != dirt.end(); ++it)
                if (!on_road(m, std::atoi(it.key().c_str()))) it.value() = std::max(0.0f, it.value().get<float>() - 0.01f);
    }
    auto t = trips(m);
    auto& wk = state(m)["week"];
    if (!wk.is_object()) wk = nlohmann::json::object();
    std::vector<Trip> keep;
    for (auto& tr : t) {
        Staff* s = find_staff(m, tr.driver);
        if (!s) continue;  // driver gone: the rig comes home with the trip dropped
        const float cond = std::clamp(condition ? condition(tr.rig) : 1.0f, 0.0f, 1.0f);
        const float rough = 1.0f - s->skill;                  // a careless driver is hard on the rig
        tr.wear = std::min(1.0f, tr.wear + 0.04f + 0.08f * rough + (tr.load.kind == "rush" ? 0.03f : 0.0f));
        // G5: weigh station now and then; bad lights or worn brakes get a fine
        if (rnd() < 0.06f && (!(lights_ok ? lights_ok(tr.rig) : true) || cond < 0.35f)) {
            out.push_back({Event::Kind::weigh_fine, tr.driver, tr.rig, s->name + " got a fine at a weigh station: the rig's lights or brakes weren't up to it.", -250.0f, 0});
            wk["fines"] = wk.value("fines", 0.0f) + 250.0f;
        }
        // D1/D3: odds of a breakdown or delay rise as the rig wears (gentle: a good rig almost never)
        const float risk = 0.01f + 0.10f * (1.0f - cond) * (1.0f - cond) + 0.03f * rough;
        if (!tr.broke_down && rnd() < risk * 0.35f) {  // D3: a breakdown call, your pick (or the driver's)
            tr.broke_down = true;
            tr.late += 1;
            StaffDecision q;
            q.id = "brk_" + std::to_string(d) + "_" + std::to_string(tr.rig);
            q.question = s->name + " broke down near " + tr.load.to + ". Pay $600 for a road call? (No: you send parts, $250, two more days.)";
            q.choices = {{"Road call", "", {{"cash", -600}, {"repair", true}, {"say", "a road call got the rig going again for $600."}}},
                         {"Send parts", "", {{"cash", -250}, {"repair", true}, {"late", 2}, {"say", "you sent parts for $250 and the rig is two more days out."}}}};
            q.due_day = d + 1;
            s->waiting.push_back(q);
            out.push_back({Event::Kind::breakdown, tr.driver, tr.rig, s->name + " broke down near " + tr.load.to + " and is waiting on you at the Haul Board.", 0, 0});
            wk["breakdowns"] = wk.value("breakdowns", 0) + 1;
            keep.push_back(tr);
            continue;
        }
        // E2: a check-in now and then (one at a time per driver)
        if (s->waiting.empty() && rnd() < 0.07f) {
            StaffDecision q;
            q.id = "ask_" + std::to_string(d) + "_" + std::to_string(tr.rig);
            q.due_day = d + 1;
            switch (pick(rnd, 5)) {
            case 0:
                q.question = s->name + ": storm coming in ahead of " + tr.load.to + ". Wait it out a day?";
                q.choices = {{"Wait", "", {{"late", 1}, {"say", "they waited out the storm, a day late but safe."}}},
                             {"Push on", "", {{"gamble", 0.35}, {"wear", 0.15}, {"say", "they pushed through the storm."}}}};
                break;
            case 1:
                q.question = s->name + ": a shortcut over the hills saves a day, but the grades are steep. Stay on the highway?";
                q.choices = {{"Highway", "", {{"say", "they stayed on the highway."}}},
                             {"Shortcut", "", {{"due", -1}, {"wear", 0.15}, {"say", "they took the shortcut and saved a day, hard on the brakes."}}}};
                break;
            case 2:
                q.question = s->name + ": a shipper in " + tr.load.to + " has a cheap load home for $400. It adds a day. Take it?";
                q.choices = {{"Take it", "", {{"pay", 400}, {"late", 1}, {"say", "they took the load home for $400 more."}}},
                             {"Come home empty", "", {{"say", "they came home empty."}}}};
                break;
            case 3:
                q.question = s->name + ": a marker light is out and there's a scale house ahead. Fix it at the truck stop for $60?";
                q.choices = {{"Fix it", "", {{"cash", -60}, {"say", "they fixed the light for $60."}}},
                             {"Chance it", "", {{"fine", 0.5}, {"say", "they chanced the scale house."}}}};
                break;
            default:
                q.question = s->name + ": the customer pays $300 more if the " + lower_first(tr.load.cargo) + " gets there a day early. Stick to the log book anyway?";
                q.choices = {{"Keep it safe", "", {{"say", "they kept to the speed limit and the log book."}}},
                             {"Drive on", "", {{"pay", 300}, {"due", -1}, {"wear", 0.1}, {"gamble", 0.25}, {"say", "they drove through the night for $300 more."}}}};
                break;
            }
            s->waiting.push_back(q);
            if (const Staff* dsp = dispatcher(m)) {  // F3: the dispatcher answers (the safe answer, or a coin flip if poor)
                const int k = dsp->skill >= 0.5f ? 0 : pick(rnd, 2);
                const nlohmann::json e = staff::answer(*s, q.id, k);
                Event ev = settle(m, s->id, e, rnd);
                ev.text = dsp->name + " handled a call from " + s->name + ": " + ev.text;
                out.push_back(ev);
            } else {
                out.push_back({Event::Kind::check_in, tr.driver, tr.rig, s->name + " has a question for you at the Haul Board.", 0, 0});
            }
        }
        if (rnd() < risk) { tr.late += 1; out.push_back({Event::Kind::late, tr.driver, tr.rig, s->name + " is running a day late.", 0, 0}); }
        if (d < tr.due + tr.late) { keep.push_back(tr); continue; }
        // back home: the shop's money, the driver's pay, the week's tally
        const bool on_time = tr.late == 0;
        const Money mo = money(tr.load, *s, fuel_cut ? fuel_cut(tr.rig) : 0.0f, on_time);
        float padded = 0;  // B2: a dishonest driver pads the fuel receipts
        if (s->honesty < 0.5f && rnd() < (0.5f - s->honesty) * 1.5f) padded = std::round(mo.fuel * 0.25f);
        Event e{Event::Kind::back, tr.driver, tr.rig, "", mo.yours - padded, tr.wear};
        e.text = s->name + " is back from " + tr.load.to + " with the " + lower_first(tr.load.cargo) + (on_time ? ", on time" : ", " + std::to_string(tr.late) + (tr.late == 1 ? " day late" : " days late")) + ".";
        if (tr.load.kind == "fleet" && !tr.load.client.empty()) e.text += fleet_mark(m, tr.load.client, on_time);
        state(m)["loads_home"] = cstate(m).value("loads_home", 0) + 1;
        s->jobs += 1;
        // B5: steps inside a rank, three steps a rank (Million-Miler caps it)
        const int per_step = 2 + 2 * s->rank;
        if (s->jobs % per_step == 0 && s->rank < 4) {
            if (++s->steps >= 3) {
                s->steps = 0;
                ++s->rank;
                s->skill = std::min(0.97f, s->skill + 0.08f);
                e.text += " " + s->name + " is a " + driver_rank_name(s->rank) + " now.";
            } else {
                s->skill = std::min(0.97f, s->skill + 0.02f);
            }
        }
        out.push_back(e);
        wk["loads"] = wk.value("loads", 0) + 1;
        wk["late"] = wk.value("late", 0) + (on_time ? 0 : 1);
        wk["gross"] = wk.value("gross", 0.0f) + mo.gross;
        wk["fuel"] = wk.value("fuel", 0.0f) + mo.fuel + padded;
        wk["wages"] = wk.value("wages", 0.0f) + mo.driver;
        auto& per = wk["drivers"][tr.driver];
        if (!per.is_object()) per = nlohmann::json::object();
        per["loads"] = per.value("loads", 0) + 1;
        per["late"] = per.value("late", 0) + (on_time ? 0 : 1);
        per["padded"] = per.value("padded", 0.0f) + padded;
        // road grime on the rig and its trailer (P1)
        auto& dirt = state(m)["dirt"];
        if (!dirt.is_object()) dirt = nlohmann::json::object();
        for (int cn : {tr.rig, tr.trailer})
            if (cn > 0) {
                const std::string k = std::to_string(cn);
                dirt[k] = std::min(0.85f, dirt.value(k, 0.0f) + 0.06f * float(tr.load.days + tr.late) + 0.3f * tr.wear);
            }
    }
    set_trips(m, keep);
    return out;
}

Event settle(Mechanic& m, const std::string& driver, const nlohmann::json& e, const Rng& rnd) {
    Event ev{Event::Kind::check_in, driver, 0, e.value("say", std::string("they carried on.")), e.value("cash", 0.0f), 0};
    auto& wk = state(m)["week"];
    if (!wk.is_object()) wk = nlohmann::json::object();
    if (ev.cash < 0) wk["repairs"] = wk.value("repairs", 0.0f) - ev.cash;
    auto t = trips(m);
    for (auto& tr : t) {
        if (tr.driver != driver) continue;
        ev.rig = tr.rig;
        tr.late += e.value("late", 0);
        tr.due += e.value("due", 0);
        tr.wear = std::min(1.0f, tr.wear + e.value("wear", 0.0f));
        tr.load.pay += e.value("pay", 0.0f);
        if (e.value("gamble", 0.0f) > 0 && rnd() < e.value("gamble", 0.0f)) {  // it didn't pay off
            tr.late += 1;
            tr.wear = std::min(1.0f, tr.wear + 0.1f);
            ev.text += " It cost them a day anyway.";
        }
        if (e.value("fine", 0.0f) > 0 && rnd() < e.value("fine", 0.0f)) {
            ev.cash -= 250.0f;
            wk["fines"] = wk.value("fines", 0.0f) + 250.0f;
            ev.text += " They got a $250 fine.";
        }
        break;
    }
    set_trips(m, t);
    return ev;
}

float fuel_cut_for(const std::vector<std::string>& rig_parts, const std::vector<std::string>& trailer_parts) {
    float cut = 0;
    for (const auto& p : rig_parts) if (p.find("Fairing") != std::string::npos) { cut += 0.08f; break; }
    for (const auto& p : rig_parts) if (p.find("Side Skirt") != std::string::npos || p.find("Chassis Skirt") != std::string::npos) { cut += 0.04f; break; }
    for (const auto& p : trailer_parts) if (p.find("Skirt") != std::string::npos) { cut += 0.07f; break; }
    return std::min(cut, 0.3f);
}

float grime(const Mechanic& m, int cn) {
    const auto& s = cstate(m);
    if (!s.contains("dirt") || !s["dirt"].is_object()) return 0.0f;
    return std::clamp(s["dirt"].value(std::to_string(cn), 0.0f), 0.0f, 0.85f);
}
void wash(Mechanic& m, int cn) {
    auto& dirt = state(m)["dirt"];
    if (dirt.is_object()) dirt.erase(std::to_string(cn));
}

bool first_load_due(const Mechanic& m) {
    return open(m) && !cstate(m).value("first_done", false) && trips(m).empty();
}
Load first_load(Mechanic& /*m*/, int d, const std::string& trailer, const Rng& rnd) {
    const std::string type = trailer == "any" || trailer.empty() ? "van" : trailer;
    const TypeRow* row = &types().front();
    for (const auto& r : types()) if (type == r.key) row = &r;
    Load l;
    l.id = -1;
    l.type = type;
    l.cargo = row->cargo[size_t(pick(rnd, int(row->cargo.size())))];
    l.from = "Millbrook";
    l.to = kTowns[1 + pick(rnd, kTownCount - 1)];
    l.run = Run::short_run;
    l.days = 1;
    l.pay = 1400.0f;
    l.until = d;
    return l;
}
Event finish_first_load(Mechanic& m, const Load& l, bool stop, const Rng& rnd) {
    float cash = l.pay - 150.0f * float(l.days);
    std::string t = "You drove the " + lower_first(l.cargo) + " to " + l.to + " yourself. ";
    if (stop) {
        cash -= 60.0f;
        t += "You pulled in at the truck stop and fixed the marker light for $60, and the scale house waved you through.";
    } else if (rnd() < 0.5f) {
        cash -= 250.0f;
        t += "The scale house caught the dead marker light: a $250 fine.";
    } else {
        t += "You rolled past the scale house with the marker light out, and nobody noticed.";
    }
    t += " After fuel the shop made $" + std::to_string(int(std::lround(cash))) + ". From here on, hired drivers run the loads.";
    state(m)["first_done"] = true;
    return {Event::Kind::back, "", 0, t, cash, 0.05f};
}

Report weekly(Mechanic& m, int d) {
    Report r;
    auto& s = state(m);
    const nlohmann::json wk = s.value("week", nlohmann::json::object());
    r.loads = wk.value("loads", 0); r.late = wk.value("late", 0); r.breakdowns = wk.value("breakdowns", 0);
    r.gross = wk.value("gross", 0.0f); r.fuel = wk.value("fuel", 0.0f); r.wages = wk.value("wages", 0.0f);
    r.repairs = wk.value("repairs", 0.0f) + wk.value("fines", 0.0f);
    r.net = std::max(-kWeekLossCap, r.gross - r.fuel - r.wages - r.repairs);
    for (const auto& st : m.staff) {
        if (st.role != StaffRole::driver) continue;
        const int days = std::max(0, d - st.hired_day);
        const nlohmann::json per = wk.contains("drivers") ? wk["drivers"].value(st.id, nlohmann::json::object()) : nlohmann::json::object();
        const int n = per.value("loads", 0), late = per.value("late", 0);
        std::string line = st.name + ": " + staff::skill_hint(st, days) + " ";
        line += n == 0 ? "No loads this week." : std::to_string(n) + (n == 1 ? " load" : " loads") + (late == 0 ? ", all on time." : ", " + std::to_string(late) + " late.");
        if (per.value("padded", 0.0f) > 0 && days > 14) line += " The fuel receipts look high.";  // B4 warning sign
        r.lines.push_back(line);
    }
    s["week"] = nlohmann::json::object();
    return r;
}

std::string driver_of(const Mechanic& m, int rig) {
    const auto& s = cstate(m);
    if (s.contains("assign") && s["assign"].is_object()) {
        const std::string k = std::to_string(rig);
        if (s["assign"].contains(k)) return s["assign"][k].get<std::string>();
    }
    return "";
}
void assign(Mechanic& m, const std::string& driver, int rig) {
    auto& a = state(m)["assign"];
    if (!a.is_object()) a = nlohmann::json::object();
    for (auto it = a.begin(); it != a.end();) {
        if (it.value() == driver) it = a.erase(it); else ++it;
    }
    if (rig > 0 && !driver.empty()) a[std::to_string(rig)] = driver;
}

std::vector<DriverAd> driver_ads(const Mechanic& m) {
    std::vector<DriverAd> out;
    const auto& s = cstate(m);
    if (s.contains("ads") && s["ads"].is_array())
        for (const auto& j : s["ads"]) out.push_back({Staff::from_json(j.value("who", nlohmann::json::object())), j.value("until", 0)});
    return out;
}
void set_driver_ads(Mechanic& m, const std::vector<DriverAd>& a) {
    auto arr = nlohmann::json::array();
    for (const auto& x : a) arr.push_back({{"who", x.who.to_json()}, {"until", x.until}});
    state(m)["ads"] = arr;
}
void weekly_driver_ads(Mechanic& m, int d, const Rng& rnd, const std::vector<std::pair<std::string, std::string>>& faces) {
    auto ads = driver_ads(m);
    ads.erase(std::remove_if(ads.begin(), ads.end(), [&](const DriverAd& a) { return a.until < d; }), ads.end());
    std::vector<std::pair<std::string, std::string>> free;
    for (const auto& f : faces) {
        bool used = false;
        for (const auto& s : m.staff) used |= s.person == f.first;
        for (const auto& a : ads) used |= a.who.person == f.first;
        if (!used) free.push_back(f);
    }
    const int n = std::min(int(free.size()), pick(rnd, 3));  // 0-2 replies (sometimes nobody)
    for (int k = 0; k < n; ++k) {
        const size_t i = size_t(pick(rnd, int(free.size())));
        Staff s;
        std::vector<Staff> all = m.staff;
        for (const auto& a : ads) all.push_back(a.who);
        s.id = staff::next_id(all, StaffRole::driver);
        s.role = StaffRole::driver;
        s.person = free[i].first;
        s.name = free[i].second;
        const float r = rnd();
        s.nature = r < 0.3f ? StaffNature::ambitious : r < 0.85f ? StaffNature::steady : StaffNature::lifer;
        s.skill = 0.25f + 0.65f * rnd();
        s.honesty = rnd() < 0.15f ? 0.2f + 0.25f * rnd() : 0.6f + 0.4f * rnd();
        s.loyalty = 0.3f;
        s.rank = s.skill > 0.75f ? 2 : s.skill > 0.5f ? 1 : 0;
        const bool greedy = rnd() < 0.2f;  // P2: the only reply asks far too much
        s.base_pay = std::round((kFairBase + 50.0f * float(s.rank)) * (greedy ? 1.8f : 1.0f) / 10.0f) * 10.0f;
        s.share = greedy ? 0.4f : kFairShare;
        ads.push_back({s, d + 10});
        free.erase(free.begin() + long(i));
    }
    set_driver_ads(m, ads);
}
bool hire_driver(Mechanic& m, size_t k, int d) {
    auto ads = driver_ads(m);
    if (k >= ads.size()) return false;
    Staff s = ads[k].who;
    s.hired_day = d;
    m.staff.push_back(s);
    ads.erase(ads.begin() + long(k));
    set_driver_ads(m, ads);
    return true;
}
void fire_driver(Mechanic& m, const std::string& id) {
    auto t = trips(m);
    t.erase(std::remove_if(t.begin(), t.end(), [&](const Trip& x) { return x.driver == id; }), t.end());
    set_trips(m, t);
    assign(m, id, 0);
    m.staff.erase(std::remove_if(m.staff.begin(), m.staff.end(), [&](const Staff& s) { return s.id == id; }), m.staff.end());
}
std::vector<Staff*> drivers(Mechanic& m) {
    std::vector<Staff*> out;
    for (auto& s : m.staff) if (s.role == StaffRole::driver) out.push_back(&s);
    return out;
}

const char* driver_rank_name(int rank) {
    static const char* n[] = {"Rookie", "Driver", "Road Hand", "Veteran", "Million-Miler"};
    return n[std::clamp(rank, 0, 4)];
}

std::vector<std::string> weekly_people(Mechanic& m, int d, const Rng& rnd) {
    std::vector<std::string> news;
    std::vector<std::pair<std::string, std::string>> going;  // id, why
    for (auto& s : m.staff) {
        if (s.role != StaffRole::driver) continue;
        const float paid_share = s.share + s.base_pay / 4000.0f, fair = kFairShare + (kFairBase + 50.0f * float(s.rank)) / 4000.0f;
        staff::week_loyalty(s, paid_share, fair);
        if (d - s.hired_day < 14 || on_road(m, std::atoi(driver_rig_key(m, s.id).c_str()))) continue;
        if (s.nature == StaffNature::lifer && s.rank >= 4 && d - s.hired_day >= 336) { going.push_back({s.id, "retired"}); continue; }
        float chance = 0;
        if (s.nature == StaffNature::ambitious && s.rank >= 3) chance = 0.05f * (1.0f - s.loyalty);
        else if (s.nature == StaffNature::steady && s.rank >= 2 && s.loyalty < 0.25f) chance = 0.03f;
        if (chance > 0 && rnd() < chance) going.push_back({s.id, "bought their own rig"});
    }
    for (const auto& [id, why] : going) {
        const Staff* s = find_staff(m, id);
        if (!s) continue;
        const std::string name = s->name;
        if (why == "retired") news.push_back(name + " retired after " + std::to_string(s->jobs) + " loads. The drivers chipped in for a cake.");
        else {
            news.push_back(name + " bought a rig of their own and moved on. They said they'd send loads your way.");
            auto& ops = state(m)["owner_ops"];
            if (!ops.is_array()) ops = nlohmann::json::array();
            ops.push_back(name);
            while (ops.size() > 6) ops.erase(ops.begin());
        }
        assign(m, id, 0);
        crew::leave(m, id, why, d);
    }
    // the dispatcher's week
    if (const Staff* dsp = dispatcher(m)) {
        auto& wk = state(m)["week"];
        if (!wk.is_object()) wk = nlohmann::json::object();
        wk["wages"] = wk.value("wages", 0.0f) + kDispatcherWeek;
        news.push_back(dsp->name + " ran dispatch this week ($" + std::to_string(int(kDispatcherWeek)) + ").");
    }
    return news;
}

const Staff* dispatcher(const Mechanic& m) {
    static thread_local Staff cache;
    const auto& s = cstate(m);
    if (!s.contains("dispatcher") || !s["dispatcher"].is_object()) return nullptr;
    cache = Staff::from_json(s["dispatcher"]);
    return &cache;
}
std::vector<DriverAd> dispatcher_ads(const Mechanic& m) {
    std::vector<DriverAd> out;
    const auto& s = cstate(m);
    if (s.contains("dsp_ads") && s["dsp_ads"].is_array())
        for (const auto& j : s["dsp_ads"]) out.push_back({Staff::from_json(j.value("who", nlohmann::json::object())), j.value("until", 0)});
    return out;
}
void weekly_dispatcher_ads(Mechanic& m, int d, int rigs, const Rng& rnd, const std::vector<std::pair<std::string, std::string>>& faces) {
    auto ads = dispatcher_ads(m);
    ads.erase(std::remove_if(ads.begin(), ads.end(), [&](const DriverAd& a) { return a.until < d; }), ads.end());
    if (rigs >= 3 && !dispatcher(m) && ads.empty() && !faces.empty() && rnd() < 0.6f) {
        const auto& f = faces[size_t(pick(rnd, int(faces.size())))];
        Staff s;
        s.id = "dsp_" + std::to_string(d);
        s.role = StaffRole::manager;  // paid by the week; kept in the haul data, not the staff list
        s.person = f.first;
        s.name = f.second;
        s.skill = 0.2f + 0.75f * rnd();
        s.honesty = 0.6f + 0.4f * rnd();
        s.base_pay = kDispatcherWeek;
        ads.push_back({s, d + 10});
    }
    auto arr = nlohmann::json::array();
    for (const auto& x : ads) arr.push_back({{"who", x.who.to_json()}, {"until", x.until}});
    state(m)["dsp_ads"] = arr;
}
bool hire_dispatcher(Mechanic& m, size_t k, int d) {
    auto ads = dispatcher_ads(m);
    if (k >= ads.size() || dispatcher(m)) return false;
    Staff s = ads[k].who;
    s.hired_day = d;
    state(m)["dispatcher"] = s.to_json();
    state(m)["dsp_ads"] = nlohmann::json::array();
    return true;
}
void fire_dispatcher(Mechanic& m, int d) {
    auto& s = state(m);
    if (!s.contains("dispatcher")) return;
    const Staff dsp = Staff::from_json(s["dispatcher"]);
    auto& f = s["former_dispatchers"];
    if (!f.is_array()) f = nlohmann::json::array();
    f.push_back({{"name", dsp.name}, {"day", d}});
    s.erase("dispatcher");
}
float dispatch_pay(const Mechanic& m) {
    const Staff* d = dispatcher(m);
    if (!d) return 0.0f;
    return d->skill >= 0.6f ? 0.08f : d->skill >= 0.4f ? 0.0f : -0.10f;
}

const std::vector<FleetClient>& fleet_roster() {
    static const std::vector<FleetClient> r = {
        {"Bluebonnet Dairy", "Lakeview", "reefer", "Milk and cheese"},
        {"Granite City Lumber", "Granite City", "flatbed", "Lumber"},
        {"Red Oak Grain Co-op", "Red Oak", "hopper", "Seed corn"},
        {"Harlan Fuel and Oil", "Harlan", "tanker", "Diesel fuel"},
        {"Fairview Furniture", "Fairview", "van", "Sofas and tables"},
        {"Cedar Falls Auto Sales", "Cedar Falls", "car", "Used cars"},
    };
    return r;
}

std::vector<std::string> fleet(const Mechanic& m) {
    std::vector<std::string> out;
    if (const auto& s = cstate(m); s.contains("fleet") && s["fleet"].is_array())
        for (const auto& f : s["fleet"]) if (f.is_object()) out.push_back(f.value("name", ""));
    return out;
}

std::vector<std::string> weekly_fleet(Mechanic& m, int d, const Rng& rnd) {
    std::vector<std::string> news;
    if (!open(m) || cstate(m).value("loads_home", 0) < kFleetLoadsNeeded) return news;
    const auto have = fleet(m);
    if (have.size() >= 3 || rnd() >= 0.3f) return news;
    std::vector<const FleetClient*> free;
    for (const auto& c : fleet_roster())
        if (std::find(have.begin(), have.end(), c.name) == have.end()) free.push_back(&c);
    if (free.empty()) return news;
    const FleetClient& c = *free[size_t(pick(rnd, int(free.size())))];
    auto& f = state(m)["fleet"];
    if (!f.is_array()) f = nlohmann::json::array();
    f.push_back({{"name", c.name}, {"since", d}, {"missed", 0}, {"on_time", 0}});
    news.push_back(std::string(c.name) + " of " + c.town + " signed a standing weekly load with you (" + type_label(c.type) + ").");
    return news;
}

bool fleet_job_due(const Mechanic& m) {
    const auto& s = cstate(m);
    return s.contains("fleet_jobs") && s["fleet_jobs"].is_array() && !s["fleet_jobs"].empty();
}
std::string take_fleet_job(Mechanic& m) {
    if (!fleet_job_due(m)) return "";
    auto& j = state(m)["fleet_jobs"];
    const std::string who = j[0].is_string() ? j[0].get<std::string>() : std::string();
    j.erase(0);
    return who;
}

}  // namespace gh::haul
