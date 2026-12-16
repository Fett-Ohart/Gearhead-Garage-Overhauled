#include "rarefinds.h"

#include <algorithm>
#include <cstdlib>

#include <nlohmann/json.hpp>

#include "achievements.h"
#include "mechanic.h"
#include "ranks.h"
#include "records.h"
#include "rival.h"

namespace gh::rarefinds {

using nlohmann::json;

namespace {

json& state(Mechanic& m) {
    if (!m.crew.is_object()) m.crew = json::object();
    json& r = m.crew["finds"];
    if (!r.is_object()) r = json::object();
    return r;
}
const json& get(const Mechanic& m) {
    static const json empty = json::object();
    if (!m.crew.is_object() || !m.crew.contains("finds") || !m.crew["finds"].is_object()) return empty;
    return m.crew["finds"];
}
float r01(const Rng& rnd) { return std::clamp(rnd ? rnd() : 0.5f, 0.0f, 0.9999f); }
int num(const std::string& s) { return std::atoi(s.c_str()); }
bool has_unlock(const Mechanic& m, const std::string& k) { return std::find(m.unlocks.begin(), m.unlocks.end(), k) != m.unlocks.end(); }
int done_jobs(const Mechanic& m, const std::string& id) {
    const json& d = get(m);
    if (!d.contains("done") || !d["done"].contains(id)) return -1;
    return d["done"][id].value("jobs", 0);
}

// One condition term.
bool term(const Mechanic& m, const std::string& t, int day) {
    const auto c = t.find(':');
    const std::string k = t.substr(0, c), v = c == std::string::npos ? "" : t.substr(c + 1);
    if (k == "badge") return badge_earned(m, v);
    if (k == "find") return done(m, v);
    if (k == "gap") {  // gap:<find>:<n>  n random jobs since that find
        const auto c2 = v.find(':');
        const int at = done_jobs(m, v.substr(0, c2));
        return at >= 0 && m.random_done - at >= num(v.substr(c2 + 1));
    }
    if (k == "rank") return ranks::tier(m) >= num(v);
    if (k == "skill") return m.skill >= num(v);
    if (k == "jobs") return m.random_done >= num(v);
    if (k == "day") return day >= num(v);
    if (k == "stat") {
        const auto c2 = v.find(':');
        return stat(m, v.substr(0, c2)) >= double(num(v.substr(c2 + 1)));
    }
    if (k == "equip") return has_unlock(m, "equip:" + v);
    if (k == "rival") return v == "peace" ? rival::phase(m) == rival::Phase::peace : false;
    if (k == "norival") {  // no rival story by then (none planned, or still to come)
        const auto p = rival::phase(m);
        return day >= num(v) && (p == rival::Phase::none || p == rival::Phase::waiting);
    }
    if (k == "secrets") return secret_count(m).found >= num(v);
    if (k == "former") {  // a hire who moved on on good terms
        if (!m.crew.is_object() || !m.crew.contains("former")) return false;
        for (const auto& f : m.crew["former"]) if (f.value("why", std::string()) == v) return true;
        return false;
    }
    return false;
}

}  // namespace

const std::vector<Find>& finds() {
    using R = Route;
    static const std::vector<Find> v = {
        // V1, V20: Old Hank
        {"model_t", "ford_model_t_1915", R::visit, "badge:barn_red+skill:2", "Old Hank", "old_hank", "Old Hank's Father's Car",
         "Old Hank leans on his cane. \"My father's Model T has sat in the barn since I was a boy. Nobody else would know what to do with it. Would you?\"",
         "Hank runs a hand along the brass lamp. \"Dad would have liked you. She's yours now. Don't you dare sell her.\"", "ford_model_t_1915", 0, {}},
        {"model_aa", "ford_model_aa_1930", R::visit, "find:model_t+gap:model_t:20", "Old Hank", "old_hank", "Hank's Farm Truck",
         "\"One more from the barn,\" Hank says. \"The old Model AA. She hauled every bale on that farm for thirty years.\"",
         "\"Keep her with the T,\" Hank says. \"They belong together.\"", "ford_model_aa_1930", 0, {}},
        // V2: Mrs. Pickett
        {"model_a", "ford_model_a_1930", R::visit, "badge:picketts_favourite+skill:2", "Mrs. Pickett", "mrs_pickett", "The Courting Car",
         "\"Harold drove me to every dance in this Model A,\" Mrs. Pickett says softly. \"I'd like to see it run again.\"",
         "A week later Mrs. Pickett is back with the keys. \"I can't drive it anymore, dear. Harold would want it with someone who cares.\"",
         "ford_model_a_1930", 0, {}},
        // V3: the travelling collector, two visits
        {"collector_1", "tbird", R::visit, "skill:2+jobs:30", "Walt Quinlan", "collector_2", "A Travelling Collector",
         "\"I collect the odd ones,\" says a man in a camel coat. \"Passing through. This one needs a firm hand before the next show.\"",
         "\"You'll do,\" he says. \"I'll be back through in a few months with something special.\"", "", 0, {}},
        {"collector_2", "cord_810_1936", R::visit, "find:collector_1+gap:collector_1:25", "Walt Quinlan", "collector_2", "The Collector Is Back",
         "The collector is back, with a coffin-nosed Cord on the trailer. \"Hidden headlights. Front-wheel drive. Treat her gently.\"",
         "\"I'm getting too old to haul her around,\" he says. \"She should stay with someone who understands her. Make me an offer?\"",
         "cord_810_1936", 9500, {}},
        // V5, V17: the film prop buyer
        {"prop_1", "chrysler_airflow_1934", R::visit, "skill:2+jobs:45", "Marla Quinn", "find_prop_buyer", "A Period Film",
         "\"We start shooting a period film in a month,\" says a woman with a clipboard. \"The Airflow has to look perfect on camera.\"",
         "\"That's a wrap,\" she says weeks later. \"The studio doesn't want the Airflow back. Yours, if you'll pay for the paperwork.\"",
         "chrysler_airflow_1934", 2500, {}},
        {"prop_2", "delorean_dmc12_1981", R::visit, "find:prop_1+gap:prop_1:30", "Marla Quinn", "find_prop_buyer", "One More for the Studio",
         "Marla is back. \"New picture, new car. Steel body, gull wings, and it has to run on the day.\"",
         "\"The sequel got canceled,\" she sighs. \"I'd rather sell it to you than to a museum.\"", "delorean_dmc12_1981", 6000, {}},
        // V6: Slick Vinnie
        {"auburn", "auburn_boattail_1935", R::offer, "skill:3+jobs:60", "Vinnie Haney", "fonz", "No Questions Asked",
         "Vinnie rolls up with a boattail Auburn behind his truck. \"Won it in a card game. Need it gone today, cash, no questions asked.\" "
         "Buy it?", "", "", 7000, {}},
        // V7: the Tucker rumor
        {"tucker", "tucker_48_1948", R::rumor, "skill:2+jobs:50", "", "", "A Barn Find",
         "The tip was right. Under forty years of dust and a tarp sits a Tucker 48, center headlight and all. The farmer wants it gone. Take it?",
         "", "", 5000,
         {"A customer swears his uncle saw a car with three headlights in a barn out past the county line.",
          "The yard man says someone came by asking about Tucker parts. Nobody asks about Tucker parts.",
          "A note in the mail, no name: \"Miller farm, Route 9. The barn with the red door.\""}},
        // V8, V11: the odd inventor
        {"inventor_1", "davis_divan_1948", R::visit, "skill:2+jobs:40", "Professor Albin", "find_inventor", "The Odd Inventor",
         "A man in a lab coat steps out of a three-wheeled car. \"The Davis Divan! Three wheels, four seats. Nobody understands it but me.\"",
         "\"I'll be back,\" he says. \"I have another oddity at home that needs a mechanic with an open mind.\"", "", 0, {}},
        {"inventor_2", "messerschmitt_kr200", R::visit, "find:inventor_1+gap:inventor_1:20", "Professor Albin", "find_inventor",
         "The Inventor Returns",
         "The professor squeezes out of a tiny bubble car. \"A Messerschmitt! Built by aircraft men. It has a tandem seat, like a cockpit.\"",
         "\"A favor for a favor,\" he says. \"Keep the Divan and the Messerschmitt. I need the room for a new invention.\"",
         "messerschmitt_kr200", 0, {}},
        {"divan", "davis_divan_1948", R::offer, "find:inventor_2", "Professor Albin", "find_inventor", "The Professor's Gift",
         "The professor's Davis Divan is parked out front with a note on the seat: \"As promised. Mind the third wheel.\" Take it in?",
         "", "", 0, {}},
        // V9: the retired racer
        {"hotshot", "crosley_hotshot_1949", R::visit, "skill:3+jobs:70", "Bill Easley", "racer_2", "The Retired Racer",
         "\"I raced this little Hotshot in the fifties,\" the old man says. \"Won Sebring in one like her. One last tune-up?\"",
         "\"She deserves a good home, and I'm not getting younger,\" he says, and hands you the keys.", "crosley_hotshot_1949", 0, {}},
        // V10: the scooter club
        {"isetta", "bmw_isetta_1955", R::visit, "badge:two_wheel_legend", "Tanya Lund", "scooter", "Grandpa's Other Bubble",
         "\"The scooter club found grandpa's other bubble,\" Tanya laughs. \"The whole front opens as the door. Can you make it run?\"",
         "\"None of us has room for it,\" she says. \"It's yours for a fair price.\"", "bmw_isetta_1955", 3000, {}},
        // V12: the park ranger
        {"amphicar", "amphicar_770_1961", R::visit, "skill:2+jobs:55", "Bill Zeller", "ranger", "Out of the Lake",
         "\"We pulled this out of the park lake,\" the ranger says. \"An Amphicar. Get it floating again and it's yours. The park can't keep it.\"",
         "The ranger shakes your hand. \"Take her for a swim sometime.\"", "amphicar_770_1961", 0, {}},
        // V13, V14: the rival
        {"turbine_lead", "chrysler_turbine_1963", R::rumor, "rival:peace", "", "", "The Rival's Tip",
         "Your rival's tip was good. In an old hangar sits a Chrysler Turbine Car, one of only 55. The owner just wants it to run again. Take it?",
         "", "", 6000, {"Your old rival stops by: \"Know where a jet car sits? I do. I'll draw you a map.\""}},
        {"turbine_rumor", "chrysler_turbine_1963", R::rumor, "norival:300+jobs:90", "", "", "The Jet Car",
         "At the end of a dirt road, in an old hangar, sits a Chrysler Turbine Car. The owner just wants it to run again. Take it?",
         "", "", 6000,
         {"A trucker says he heard a car that sounded like a jet out on the old air base road.",
          "The parts counter got a call for a turbine igniter. For a car.",
          "A customer shows you a snapshot: a bronze coupe with jet-age wheels, in a hangar by the old air base."}},
        {"avanti", "studebaker_avanti_1963", R::offer, "rival:peace", "", "rival", "A Peace Offering",
         "Your rival's prized Avanti is parked in your lot with a note: \"Every shop needs a showpiece. Yours for what I paid for it.\" Buy it?",
         "", "", 5500, {}},
        {"avanti_lot", "studebaker_avanti_1963", R::offer, "norival:280+skill:3", "", "", "A Rare Lot",
         "The auction house calls: a Studebaker Avanti came in from an estate and they'd sell it to you before the sale. Buy it?",
         "", "", 6500, {}},
        // V15: the race team owner
        {"superbird", "plymouth_superbird_1970", R::offer, "badge:track_day+skill:3", "", "racer", "A Wing Car for Sale",
         "A race team owner is selling off the old wing car: a Plymouth Superbird, nose cone, tall wing and all. Buy it?",
         "", "", 8000, {}},
        // V16: a pure surprise at the auction
        {"bricklin", "bricklin_sv1_1974", R::offer, "day:60+skill:2", "", "", "A Surprise Lot",
         "The auction house has a surprise lot: a Bricklin SV-1, safety car of the seventies, gull wings and all. Buy it before the sale?",
         "", "", 4500, {}},
        // V4: the estate auction (Grand Mekada)
        {"duesenberg", "duesenberg_j_1930", R::offer, "rank:6", "", "", "The Estate Auction",
         "An invitation comes for Grand Mekadas only: an estate sale, and its last lot is a Duesenberg Model J. The bidding stops at your name. "
         "Buy it?", "", "", 15000, {}},
        // V18: the dairy
        {"divco", "divco_milk_truck_1955", R::offer, "jobs:120", "", "", "The Last Milk Truck",
         "The local dairy has gone to new trucks. They'd rather their last Divco milk truck went to the shop that kept it running. Buy it?",
         "", "", 2000, {}},
        // V19, V23: story rewards
        {"power_wagon", "dodge_power_wagon_1946", R::offer, "badge:mud_season_champion", "", "", "Mud Season Reward",
         "For Mud Season, the trail club pooled their money and found you a 1946 Power Wagon. It's parked out front.", "", "", 0, {}},
        {"vincent", "vincent_black_shadow", R::offer, "badge:two_wheel_legend", "", "", "Two Wheels Legend",
         "The bike club leaves a Vincent Black Shadow in your lot with a ribbon on the tank: \"For the best two-wheel mechanic in the county.\"",
         "", "", 0, {}},
        // V21: the veteran's grandkid
        {"willys", "willys_mb_1943", R::visit, "skill:2+jobs:35", "Sam Ortega", "find_veteran_kid", "Grandpa's Jeep",
         "\"Grandpa drove this jeep across France,\" the young customer says. \"He'd want it running for the parade.\"",
         "\"After the parade, we talked,\" they say. \"Grandpa wants it with you. He says you earned it.\"", "willys_mb_1943", 0, {}},
        // V22: a pure surprise at the junkyard
        {"land_rover", "land_rover_series1_1950", R::offer, "day:90+jobs:40", "", "yardman", "A Barn Find",
         "The yard man calls: a farmer cleared his barn and dropped off a 1950 Land Rover. \"Thought of you first.\" Buy it?", "", "", 2500, {}},
        // V24: a lifer's farewell gift, or the retired racer
        {"indian", "indian_chief_1946", R::offer, "stat:crew_retired:1", "", "", "A Farewell Gift",
         "On their last day, your retiring hire rolls in an Indian Chief. \"Rebuilt her on my lunch breaks for years. She's yours, boss.\"",
         "", "", 0, {}},
        {"indian_racer", "indian_chief_1946", R::offer, "find:hotshot+day:240", "Bill Easley", "racer_2", "One More from the Racer",
         "The retired racer is back on an Indian Chief. \"My last bike. My knees are done. I'd like it to go to you.\"", "", "", 0, {}},
        // V25: a secret badge reward
        {"brough", "brough_superior_ss100", R::offer, "secrets:5", "", "", "Secret Keeper's Prize",
         "A crate arrives with no return address. Inside: a Brough Superior SS100, the Rolls-Royce of motorcycles. A note: \"For finding "
         "what others miss.\"", "", "", 0, {}},
        // V26: a friendly former hire
        {"knucklehead", "harley_knucklehead_1936", R::offer, "former:moved on+jobs:80", "", "", "A Thank-You",
         "A former hire, doing well in their own shop now, rides up on a 1936 Knucklehead. \"For all the work you sent my way. And for teaching me.\"",
         "", "", 0, {}},
        // V27, V28: road trips
        {"airstream", "airstream_clipper_1936", R::offer, "badge:king_of_the_road", "", "", "Road Trip",
         "A family back from the road trip of their lives leaves their 1936 Airstream Clipper with you. \"It's done its last mile with us.\" "
         "It's yours.", "", "", 0, {}},
        {"gmc_motorhome", "gmc_motorhome_1973", R::offer, "equip:heavy_bay+stat:rig_jobs:10", "", "", "A Motorhome for Sale",
         "A retired couple wants to sell their 1973 GMC Motorhome to someone with a proper heavy bay. Buy it?", "", "", 6000, {}},
        // V29: the long rumor chain through the one-offs
        {"dream_car", "dream_car_1950s", R::rumor, "find:collector_2+find:inventor_2+find:hotshot", "", "", "The Dream Car",
         "The last clue was right. Behind a factory wall, under a canvas cover, sits a 1950s dream car: bubble top, fins, never sold. "
         "The owner's grandson wants it gone. Take it?",
         "", "", 12000,
         {"The collector writes: \"There's a story about a show car that never came back from the 1956 tour.\"",
          "The professor calls: \"That show car? Its turbine designer was my teacher. He said it went to a carmaker's warehouse.\"",
          "The old racer remembers driving it once, on a test track, in secret.",
          "A customer's grandfather worked at the old factory. \"Behind the false wall,\" he says, \"ask for Mr. Stahl.\""}},
        // V30: the moonshiner's grandkid
        {"moonshine", "moonshiner_coupe_1940", R::visit, "skill:2+jobs:65", "Jesse Pruitt", "find_moonshine_kid", "The Family Coupe",
         "\"Granddad ran shine in this coupe,\" the kid grins. \"Hidden tank in the trunk, big engine. Never got caught. Can you fix her?\"",
         "\"Mama won't let it in her garage,\" they say. \"Granddad says you keep it. Just never ask what the tank was for.\"",
         "moonshiner_coupe_1940", 0, {}},
    };
    return v;
}

const Find* find(const std::string& id) {
    for (const auto& f : finds()) if (id == f.id) return &f;
    return nullptr;
}

bool done(const Mechanic& m, const std::string& id) {
    const json& d = get(m);
    return d.contains("done") && d["done"].is_object() && d["done"].contains(id);
}

void mark_done(Mechanic& m, const std::string& id, int day) {
    json& s = state(m);
    s["done"][id] = {{"day", day}, {"jobs", m.random_done}};
    if (s.value("active", std::string()) == id) s.erase("active");
}

// What the find leaves you with: a visit's gives, else its own vehicle ("" for a visit that gives nothing yet).
std::string prize(const Find& f) { return f.route == Route::visit ? std::string(f.gives) : std::string(f.folder); }
// A vehicle already found by another route is not offered again (two routes to the Turbine, the Avanti, the Indian).
static bool folder_found(const Mechanic& m, const Find& f) {
    const std::string p = prize(f);
    if (p.empty()) return false;
    const json& d = get(m);
    for (const auto& g : finds())
        if (std::string(g.id) != f.id && prize(g) == p && done(m, g.id) && !d["done"][g.id].value("declined", false)) return true;
    return false;
}

bool open(const Mechanic& m, const Find& f, int day) {
    if (m.sandbox || done(m, f.id) || folder_found(m, f)) return false;
    const json& d = get(m);
    if (d.contains("later") && d["later"].contains(f.id) && day < d["later"][f.id].get<int>()) return false;
    std::string w = f.when;
    size_t at = 0;
    while (at <= w.size()) {
        const size_t plus = w.find('+', at);
        const std::string t = w.substr(at, plus == std::string::npos ? std::string::npos : plus - at);
        if (!t.empty() && !term(m, t, day)) return false;
        if (plus == std::string::npos) break;
        at = plus + 1;
    }
    return true;
}

float chance(const Mechanic& m, const Find& f) {
    const json& d = get(m);
    const int seen = d.contains("seen") && d["seen"].contains(f.id) ? d["seen"][f.id].get<int>() : m.random_done;
    // a few percent at first, sure within about 40 jobs (or weeks)
    return std::min(1.0f, 0.04f + float(std::max(0, m.random_done - seen)) / 40.0f);
}

static void note_seen(Mechanic& m, const Find& f) {
    json& s = state(m)["seen"];
    if (!s.is_object()) s = json::object();
    if (!s.contains(f.id)) s[f.id] = m.random_done;
}

std::string active(const Mechanic& m) { return get(m).value("active", std::string()); }
void set_active(Mechanic& m, const std::string& id) { state(m)["active"] = id; }

const Find* visit_due(Mechanic& m, int day, const Have& have, const Rng& rnd) {
    if (!active(m).empty()) return nullptr;
    for (const auto& f : finds()) {
        if (f.route != Route::visit || !open(m, f, day) || (have && !have(f.folder))) continue;
        if (*f.gives && have && !have(f.gives)) continue;
        bool owed = false;
        if (const json& d = get(m); d.contains("owed")) for (const auto& e : d["owed"]) owed = owed || e == f.id;
        if (owed) continue;
        note_seen(m, f);
        if (r01(rnd) < chance(m, f)) return &f;
    }
    return nullptr;
}

After visit_done(Mechanic& m, const std::string& id, int day) {
    After a;
    const Find* f = find(id);
    if (!f) return a;
    if (!*f->gives) mark_done(m, id, day);
    else state(m).erase("active");
    a.text = f->after;
    a.folder = f->gives;
    a.price = f->price;
    return a;
}

Week weekly(Mechanic& m, int day, const Have& have, const Rng& rnd) {
    Week w;
    if (m.sandbox) return w;
    json& s = state(m);
    if (s.contains("owed") && s["owed"].is_array() && !s["owed"].empty())
        if (const Find* f = find(s["owed"][0].get<std::string>())) { w.offer = f; w.owed = f->route == Route::visit; }
    for (const auto& f : finds()) {
        if (f.route == Route::visit || !open(m, f, day) || (have && !have(f.folder))) continue;
        note_seen(m, f);
        if (f.route == Route::rumor) {
            json& r = s["rumor"];
            if (!r.is_object()) r = json::object();
            const int step = r.value(f.id, 0);
            if (step < int(f.tips.size())) {
                if (r01(rnd) < 0.6f) {
                    w.news.push_back(f.tips[size_t(step)]);
                    r[f.id] = step + 1;
                }
                continue;
            }
        }
        if (!w.offer && r01(rnd) < std::max(0.25f, chance(m, f))) w.offer = &f;
    }
    return w;
}

void owe(Mechanic& m, const std::string& id) {
    json& o = state(m)["owed"];
    if (!o.is_array()) o = json::array();
    for (const auto& e : o) if (e == id) return;
    o.push_back(id);
}

static void unowe(Mechanic& m, const std::string& id) {
    json& o = state(m)["owed"];
    if (!o.is_array()) return;
    for (size_t i = o.size(); i-- > 0;) if (o[i] == id) o.erase(i);
}

void delivered(Mechanic& m, const std::string& id, int day) {
    unowe(m, id);
    mark_done(m, id, day);
}

void declined(Mechanic& m, const std::string& id, int day) {
    unowe(m, id);
    const Find* f = find(id);
    if (f && f->route == Route::rumor) {  // the barn can wait
        state(m)["later"][id] = day + 56;
        return;
    }
    mark_done(m, id, day);
    state(m)["done"][id]["declined"] = true;
}

std::vector<Row> collection(const Mechanic& m) {
    static const std::vector<std::pair<const char*, const char*>> rares = {
        {"ford_model_t_1915", "Ford Model T"}, {"ford_model_a_1930", "Ford Model A"}, {"cord_810_1936", "Cord 810"},
        {"duesenberg_j_1930", "Duesenberg Model J"}, {"chrysler_airflow_1934", "Chrysler Airflow"}, {"auburn_boattail_1935", "Auburn Boattail"},
        {"tucker_48_1948", "Tucker 48"}, {"davis_divan_1948", "Davis Divan"}, {"crosley_hotshot_1949", "Crosley Hotshot"},
        {"bmw_isetta_1955", "BMW Isetta"}, {"messerschmitt_kr200", "Messerschmitt KR200"}, {"amphicar_770_1961", "Amphicar 770"},
        {"chrysler_turbine_1963", "Chrysler Turbine Car"}, {"studebaker_avanti_1963", "Studebaker Avanti"},
        {"plymouth_superbird_1970", "Plymouth Superbird"}, {"bricklin_sv1_1974", "Bricklin SV-1"}, {"delorean_dmc12_1981", "DeLorean DMC-12"},
        {"divco_milk_truck_1955", "Divco Milk Truck"}, {"dodge_power_wagon_1946", "Dodge Power Wagon"}, {"ford_model_aa_1930", "Ford Model AA"},
        {"willys_mb_1943", "Willys MB"}, {"land_rover_series1_1950", "Land Rover Series I"}, {"vincent_black_shadow", "Vincent Black Shadow"},
        {"indian_chief_1946", "Indian Chief"}, {"brough_superior_ss100", "Brough Superior SS100"}, {"harley_knucklehead_1936", "Knucklehead"},
        {"airstream_clipper_1936", "Airstream Clipper"}, {"gmc_motorhome_1973", "GMC Motorhome"}, {"dream_car_1950s", "1950s Dream Car"},
        {"moonshiner_coupe_1940", "Moonshiner Coupe"},
    };
    std::vector<Row> v;
    const json& d = get(m);
    for (const auto& [folder, name] : rares) {
        bool got = false;
        for (const auto& f : finds())
            if (prize(f) == folder && done(m, f.id) && !d["done"][f.id].value("declined", false)) got = true;
        v.push_back({got ? name : "???", got});
    }
    return v;
}

}  // namespace gh::rarefinds
