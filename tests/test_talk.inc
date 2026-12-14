// Enhanced customer talk (src/talk.*): the line library, who may say what (C1-C8), the memory that keeps lines
// fresh, mood jobs (B1-B10) and the customer events (D1-D15).
#include <filesystem>
#include <fstream>
#include <random>
#include <regex>

#include "career.h"
#include "dialog.h"
#include "font.h"
#include "storyfaces.h"
#include "talk.h"

namespace {

struct TalkWorld {
    gh::AssetPack pack;
    gh::CommentBook book;
    gh::talk::Library lib;
    std::vector<gh::CarInfo> cars;
    std::vector<gh::DecalDef> decals;
    bool ok = false;
    TalkWorld() {
        if (!pack.open(assets_dir()) || !gh::load_comments(pack, book)) return;
        gh::load_kind_profiles(pack);
        std::string err;
        // the library from the repository, so the test sees the lines as written (the pack may be older)
        gh::talk::Library from_pack;
        if (!gh::talk::load_library(pack, book, from_pack, err)) {}
        lib = from_pack;
        lib.cats.clear();
        lib.pools.clear();
        for (const auto& f : std::filesystem::directory_iterator(gh::u8path(GH_SOURCE_DIR) / "data" / "talk")) {
            const std::string name = gh::u8str(f.path().filename());
            if (f.path().extension() != ".txt" || name == "cast.txt") continue;
            std::ifstream in(f.path(), std::ios::binary);
            std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            if (name == "vehicles.txt") {
                lib.vehicles.clear();
                if (!gh::talk::parse_vehicles(text, lib, err)) { std::printf("  %s\n", err.c_str()); return; }
                continue;
            }
            if (!gh::talk::parse_library(text, "talk/" + name, lib, err)) { std::printf("  %s\n", err.c_str()); return; }
        }
        {
            std::ifstream in(gh::u8path(GH_SOURCE_DIR) / "data" / "talk" / "cast.txt", std::ios::binary);
            std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            if (!gh::talk::parse_cast(text, lib, err)) return;
            for (auto& p : lib.cast) if (p.call.empty()) p.call = p.name;
        }
        cars = gh::list_cars(pack);
        decals = gh::load_decals(pack);
        ok = !lib.cats.empty() && !lib.cast.empty();
    }
};
TalkWorld& talk_world() { static TalkWorld w; return w; }

// One random customer from start to pickup, as main.cpp does it.
struct Visit { gh::Job job; gh::talk::PickupResult res; const gh::CarInfo* car = nullptr; };
std::optional<Visit> talk_visit(TalkWorld& w, gh::talk::State& st, const std::function<float()>& rnd, int skill = 3,
                                gh::talk::When when = {}) {
    std::vector<const gh::CarInfo*> pool;
    for (const auto& c : w.cars) if (c.id != gh::kSantaCarId && c.id < 1000 || c.kind == gh::VehicleKind::bike) pool.push_back(&c);
    for (int tries = 0; tries < 10; ++tries) {
        const gh::CarInfo* ci = gh::pick_vehicle(pool, rnd(), rnd());
        gh::CarDef def;
        std::string err;
        if (!ci || !gh::load_cardef(w.pack, ci->folder, def, err) || def.parts.empty()) continue;
        auto job = gh::make_random_job(w.book, def, rnd, {skill, true, true, true, true});
        if (!job) continue;
        gh::talk::DressInput in;
        in.car = ci;
        in.kind_id = gh::kind_key(*ci);
        in.noun = gh::kind_profile(def).noun;
        in.skill = skill;
        in.when = when;
        if (in.when.weather.empty()) in.when.weather = "clear";
        in.def = &def;
        in.pack = &w.pack;
        in.lot = {"Torino"};
        if (!gh::talk::dress_job(w.lib, st, *job, in, rnd)) return std::nullopt;
        gh::Job& j = *job;
        gh::add_extras(j, def, w.decals, skill, rnd, [&](const std::string& k, const std::map<std::string, std::string>& sl, const std::string& line) {
            return gh::talk::extra_line(w.lib, st, j, k, sl, line, rnd); });
        gh::talk::mood_deal(w.lib, st, j, in, rnd);
        gh::talk::Pickup p;
        p.seconds = int(float(gh::talk::expected_seconds(j)) * (0.4f + 2.0f * rnd()));
        Visit v;
        v.res = gh::talk::pickup(w.lib, st, j, p, in, rnd);
        v.job = j;
        v.car = ci;
        return v;
    }
    return std::nullopt;
}

bool has_phrase(const std::string& text, const std::string& phrase) {
    std::string t = text, p = phrase;
    for (char& c : t) c = char(std::tolower(static_cast<unsigned char>(c)));
    for (char& c : p) c = char(std::tolower(static_cast<unsigned char>(c)));
    return std::regex_search(t, std::regex("(^|[^a-z])" + p + "($|[^a-z])"));
}

}  // namespace

TEST(talk_parse_and_fill) {
    gh::talk::Library lib;
    std::string err;
    CHECK(gh::talk::parse_library("; c\n@pool fname\nEarl\n@story mood=angry age=adult\nMy {kid} took the {car}. then=teen:joyride\n"
                                  "@close mood=happy,excited\n{Bye|See you} later.\n", "t.txt", lib, err));
    CHECK(lib.lines("story").size() == 1 && lib.lines("story")[0].then == "teen:joyride");
    CHECK(lib.lines("story")[0].text == "My {kid} took the {car}.");
    CHECK(lib.lines("close")[0].filter.at("mood").size() == 2);
    CHECK(lib.pools["fname"].size() == 1);
    gh::talk::Library bad;
    CHECK(!gh::talk::parse_library("@nonsense\nHi.\n", "b.txt", bad, err) && err.find("unknown category") != std::string::npos);
    CHECK(!gh::talk::parse_library("@story moood=angry\nHi.\n", "b.txt", bad, err) && err.find("unknown filter") != std::string::npos);
    CHECK(!gh::talk::parse_library("Hi.\n", "b.txt", bad, err));
    // Filling: slots, choices, a/an, capitals.
    gh::talk::Ctx c;
    c.car = "Escort";
    c.slots["kid"] = "son";
    auto rnd = [] { return 0.0f; };
    CHECK(gh::talk::fill(lib, "my {kid} hit a {car}. it hurt.", c, rnd) == "My son hit an Escort. It hurt.");
    CHECK(gh::talk::fill(lib, "{Bye|See you} {friend}.", c, rnd) == "Bye Earl.");
    CHECK(gh::talk::fill(lib, "a F-350 and a {car} and a unicorn.", c, rnd) == "An F-350 and an Escort and a unicorn.");
    // A line that needs a job slot ({offer}) is skipped when the job has none.
    gh::talk::Library l2;
    CHECK(gh::talk::parse_library("@haggle_ask\nHow about {offer}?\n", "h.txt", l2, err));
    gh::talk::State st;
    CHECK(gh::talk::pick_line(l2, st, "haggle_ask", c, rnd) == nullptr);
    c.slots["offer"] = "$90";
    CHECK(gh::talk::say(l2, st, "haggle_ask", c, rnd) == "How about $90?");
}

TEST(talk_fit_rules) {
    gh::talk::Library lib;
    std::string err;
    CHECK(gh::talk::parse_library("@story mood=angry age=teen\nTeen line.\n@story mood=angry role=cop\nCop line.\n"
                                  "@story mood=angry vehicle=bike\nBike line.\n@story mood=angry holiday=halloween\nSpooky line.\n",
                                  "f.txt", lib, err));
    gh::talk::Person cop;
    cop.id = "cop";
    cop.roles = {"cop"};
    gh::talk::Ctx c;
    c.person = &cop;
    c.mood = "angry";
    c.age = gh::talk::Age::adult;
    const auto& L = lib.lines("story");
    CHECK(!gh::talk::fits(L[0], c) && gh::talk::fits(L[1], c) && !gh::talk::fits(L[2], c) && !gh::talk::fits(L[3], c));
    c.age = gh::talk::Age::teen;
    c.vehicle = "bike";
    c.when.month = 10;
    c.when.day = 31;
    CHECK(gh::talk::fits(L[0], c) && gh::talk::fits(L[2], c) && gh::talk::fits(L[3], c));
    c.mood = "happy";
    CHECK(!gh::talk::fits(L[0], c));
    // When: seasons, holidays, time of day, a day's weather is the same all day.
    gh::talk::When w;
    w.month = 7; w.day = 3; w.hour = 9;
    CHECK(w.season() == "summer" && w.holiday() == "july4" && w.time() == "morning");
    w.month = 12; w.day = 30; w.hour = 23;
    CHECK(w.season() == "winter" && w.holiday() == "newyear" && w.time() == "night");
    CHECK(gh::talk::When::weather_for(2026, 1, 5) == gh::talk::When::weather_for(2026, 1, 5));
    for (int d = 1; d <= 28; ++d) CHECK(gh::talk::When::weather_for(2026, 7, d) != "snow");
    CHECK(gh::talk::short_car_name("1967 Ford Mustang", 4) == "Mustang");
    CHECK(gh::talk::short_car_name("2004 Honda Civic Si", 900) == "Civic Si");
    CHECK(gh::talk::vehicle_group("bike") == "bike" && gh::talk::vehicle_group("atv") == "offroad" && gh::talk::vehicle_group("car") == "car");
}

TEST(talk_checker_catches_misfits) {  // C8: the checker flags each kind of mistake
    gh::talk::Library lib;
    std::string err;
    CHECK(gh::talk::parse_library("@story mood=angry\nMy kid wrecked it.\n"          // a teen could say it
                                  "@story mood=angry age=teen\nMy {kid} wrecked it.\n"  // {kid} for a teen
                                  "@story mood=sad age=senior\nBefore my dad finds out, fix it.\n"
                                  "@story mood=neutral\nMy car is broken.\n"         // "car" said for any vehicle
                                  "@story mood=neutral\nThis {nonsense} is broken.\n"
                                  "@story mood=neutral\nWhat the hell.\n"
                                  "@story mood=nervous\nHi.\n"
                                  "@story mood=neutral\nNo full stop\n"
                                  "@story mood=neutral vehicle=car\nMy car is fine.\n"
                                  "@story mood=neutral\nIt goes to the car wash.\n", "bad.txt", lib, err));
    const auto bad = gh::talk::check_library(lib);
    auto flagged = [&](int line, const char* what) {
        for (const auto& b : bad) if (b.find("bad.txt:" + std::to_string(line) + ":") == 0 && b.find(what) != std::string::npos) return true;
        return false;
    };
    CHECK(flagged(2, "teen can't say 'my kid'"));
    CHECK(flagged(4, "{kid} can't be said by a teen"));
    CHECK(flagged(6, "senior can't say 'before my dad finds out'"));
    CHECK(flagged(8, "says 'car'"));
    CHECK(flagged(10, "unknown slot"));
    CHECK(flagged(12, "not family-friendly"));
    CHECK(flagged(14, "unknown mood"));
    CHECK(flagged(16, "doesn't end a sentence"));
    for (const auto& b : bad) CHECK(b.find("bad.txt:18:") != 0 && b.find("bad.txt:20:") != 0);  // fine as written
}

TEST(talk_library_passes_checks) {
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    const auto bad = gh::talk::check_library(w.lib);
    for (const auto& b : bad) std::printf("  %s\n", b.c_str());
    CHECK(bad.empty());
    CHECK(w.lib.size() >= 900);
    CHECK(w.lib.cast.size() >= 30);
    // Every mood a story can start from has lines, and every mood the pickup can end in has a thank-you.
    for (const auto& m : gh::talk::moods()) {
        if (m == "tears" || m == "starstruck") continue;
        gh::talk::Ctx c;
        c.mood = m;
        int n = 0;
        for (const auto& l : w.lib.lines("story")) n += gh::talk::fits(l, c);
        if (m != "shocked") CHECK(n >= 6);
    }
    for (const char* r : {"great", "good", "slow", "sloppy"}) {
        gh::talk::Ctx c;
        c.result = r;
        int n = 0;
        for (const auto& l : w.lib.lines("thank")) n += gh::talk::fits(l, c);
        CHECK(n >= 6);
    }
}

TEST(talk_memory_keeps_lines_fresh) {
    gh::talk::Library lib;
    std::string err;
    std::string text = "@close mood=neutral\n";
    for (int i = 0; i < 10; ++i) text += "Line number " + std::to_string(i) + ".\n";
    CHECK(gh::talk::parse_library(text, "m.txt", lib, err));
    gh::talk::Person a, b;
    a.id = "a";
    b.id = "b";
    gh::talk::State st;
    std::mt19937 gen(5);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    gh::talk::Ctx c;
    c.person = &a;
    std::set<std::string> said;
    for (int i = 0; i < 10; ++i) said.insert(gh::talk::say(lib, st, "close", c, rnd));
    CHECK(said.size() == 10);  // ten visits, ten different lines
    CHECK(st.repeats == 0);
    c.person = &b;  // someone else avoids what the shop heard lately too: nothing fresh is left, so the oldest comes back
    std::string s = gh::talk::say(lib, st, "close", c, rnd);
    CHECK(!s.empty());
    c.person = &a;  // a has said them all: the one said longest ago comes back first
    const uint32_t first = st.said["a"].front();
    gh::talk::say(lib, st, "close", c, rnd);
    CHECK(st.said["a"].back() == first);
    // The memory goes in the save and comes back.
    auto back = gh::talk::State::from_json(nlohmann::json::parse(st.to_json().dump()));
    CHECK(back.said["a"] == st.said["a"] && back.recent.size() == st.recent.size());
}

TEST(talk_jobs_fit_the_customer) {
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    std::mt19937 gen(11);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    gh::talk::State st;
    int teens = 0, seniors = 0, bikes = 0, moods_seen = 0;
    std::set<std::string> moods, flags;
    for (int i = 0; i < 400; ++i) {
        gh::talk::When when;
        when.month = 1 + i % 12;
        when.day = 1 + (i * 7) % 28;
        when.hour = (i * 5) % 24;
        when.weather = gh::talk::When::weather_for(2026, when.month, when.day);
        auto v = talk_visit(w, st, rnd, 1 + i % 4, when);
        if (!v) continue;
        const gh::Job& j = v->job;
        const std::string req = j.request(), thanks = v->res.text;
        const std::string age = j.talk.value("age", "");
        CHECK(!req.empty() && !thanks.empty());
        CHECK(req.find('{') == std::string::npos && thanks.find('{') == std::string::npos);
        CHECK(req.size() <= 340);  // a semi with a long missing-parts list can run a little past 330
        CHECK(req.find("  ") == std::string::npos);
        const gh::talk::Person* who = w.lib.person(gh::talk::job_person(j));
        CHECK(who != nullptr);
        moods.insert(gh::talk::job_mood(j));
        for (const char* f : {"plain", "rush", "haggle", "call", "bad", "mystery", "back", "follow", "referred"})
            if (j.talk.contains(f) && j.talk[f] != false) flags.insert(f);
        if (age == "teen") {  // no teen with kids or a spouse
            ++teens;
            for (const char* p : {"my kid", "my son", "my daughter", "my wife", "my husband", "my grandson", "my granddaughter", "my teenager"}) {
                CHECK(!has_phrase(req, p));
                CHECK(!has_phrase(thanks, p));
            }
        }
        if (age == "senior") {
            ++seniors;
            for (const char* p : {"before my dad finds out", "before my mom finds out", "my parents", "homework"}) CHECK(!has_phrase(req, p));
        }
        if (v->car && v->car->kind == gh::VehicleKind::bike) {  // bike customers talk about bikes
            ++bikes;
            std::string bq = req;  // a regular's last car may be the Indycar
            for (size_t at; (at = bq.find("Indy car")) != std::string::npos;) bq.erase(at, 8);
            CHECK(!has_phrase(bq, "car") || bq.find("car wash") != std::string::npos || bq.find("car show") != std::string::npos);
        }
        if (gh::talk::job_flag(j, "haggle")) CHECK(gh::talk::haggle_price(j) < j.fee);
        if (gh::talk::job_flag(j, "rush")) {
            bool timer = false;
            for (const auto& e : j.extras) timer |= e.kind == gh::Job::Extra::deadline;
            CHECK(timer);
        }
        if (gh::talk::job_flag(j, "mystery")) CHECK(j.hints().size() >= 2);
        if (v->res.result == "slow") CHECK(!gh::talk::positive_mood(v->res.mood));
        { auto back = gh::job_from_json(gh::job_to_json(j)); CHECK(back && back->talk == j.talk); }
    }
    moods_seen = int(moods.size());
    CHECK(moods_seen >= 11);
    CHECK(teens > 0 && seniors > 0 && bikes > 0);
    for (const char* f : {"plain", "rush", "haggle", "call", "mystery", "back"}) CHECK(flags.count(f));
    CHECK(!st.people.empty());
}

TEST(talk_variety_over_a_week) {  // Fett's rule: a customer met again and again never says the same line
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    for (unsigned seed : {1u, 2u, 3u}) {
        std::mt19937 gen(seed);
        std::uniform_real_distribution<float> u(0.0f, 0.9999f);
        auto rnd = [&] { return u(gen); };
        gh::talk::State st;
        int visits = 0;
        for (int i = 0; i < 120; ++i) visits += talk_visit(w, st, rnd).has_value();
        CHECK(visits >= 110);
        int most = 0;
        for (const auto& [id, l] : st.people) most = std::max(most, l.jobs);
        CHECK(most >= 5);  // plenty of the same faces
        if (st.repeats > 0) for (const auto& [k, n] : st.repeat_cats) std::printf("  seed %u: %s said again %d\n", seed, k.c_str(), n);
        CHECK(st.repeats == 0);
    }
}

TEST(talk_follow_ups_and_word_of_mouth) {
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    std::mt19937 gen(21);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    gh::talk::State st;
    std::set<std::string> follows;
    int referred = 0, queued = 0;
    for (int i = 0; i < 600; ++i) {
        auto v = talk_visit(w, st, rnd);
        if (!v) continue;
        if (v->job.talk.contains("follow")) follows.insert(v->job.talk["follow"].get<std::string>());
        if (v->job.talk.value("referred", false)) ++referred;
        if (v->job.talk.contains("then")) ++queued;
    }
    CHECK(queued > 10);
    CHECK(follows.size() >= 4);
    CHECK(referred > 0);
    // A teen's hidden damage brings the parent in later, never the teen saying "my kid".
    gh::talk::State s2;
    s2.counter = 10;
    s2.pending.push_back({"parent:hidden", "teen", "Escort", 5, 30, 0});
    for (int i = 0; i < 30 && !s2.pending.empty(); ++i) {
        auto v = talk_visit(w, s2, rnd);
        if (v && v->job.talk.value("follow", "") == "hidden") {
            const gh::talk::Person* p = w.lib.person(gh::talk::job_person(v->job));
            CHECK(p && p->age == gh::talk::Age::adult);
            break;
        }
    }
}

TEST(talk_pickup_matches_the_work) {
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    std::mt19937 gen(31);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    gh::talk::State st;
    gh::Job j;
    j.id = gh::kRandomJobId;
    j.start = {{0, 1, 1}, {0, 2, 1}};
    j.phases = {{0, "Fix it.", 0}, {1, "Fix it.", 0}, {2, "Thanks.", 1}};
    j.talk = {{"person", "granny"}, {"age", "senior"}, {"mood", "sad"}, {"car", "Mustang"}};
    gh::talk::DressInput in;
    in.when.weather = "clear";
    gh::talk::Pickup p;
    p.seconds = 30;  // very fast
    auto r = gh::talk::pickup(w.lib, st, j, p, in, rnd);
    CHECK(r.result == "great" && gh::talk::positive_mood(r.mood) && !r.text.empty());
    p.seconds = gh::talk::expected_seconds(j) * 3;  // very slow
    r = gh::talk::pickup(w.lib, st, j, p, in, rnd);
    CHECK(r.result == "slow" && !gh::talk::positive_mood(r.mood));
    // A job that meant a lot, left far too long, ends in tears now and then (never happy ones).
    bool cried = false;
    for (int i = 0; i < 30; ++i) {
        r = gh::talk::pickup(w.lib, st, j, p, in, rnd);
        if (r.mood == "crying") { cried = true; CHECK(!r.text.empty() && r.text.find('{') == std::string::npos); }
    }
    CHECK(cried && !gh::talk::positive_mood("crying"));
    p.seconds = 60;
    p.paint_in = 3;
    p.paint_out = 11;  // Lilac: Grandma Rose's favorite (cast.txt)
    r = gh::talk::pickup(w.lib, st, j, p, in, rnd);
    CHECK(r.result == "great" && r.text.find("Lilac") != std::string::npos);
    j.talk["mood"] = "angry";
    p = {};
    p.seconds = 60;
    r = gh::talk::pickup(w.lib, st, j, p, in, rnd);
    CHECK(r.turned_around);
    // A bad payer: short, or a check that bounces and is paid back a few customers later.
    j.talk["bad"] = true;
    bool bounced = false, shorted = false;
    for (int i = 0; i < 20; ++i) {
        r = gh::talk::pickup(w.lib, st, j, p, in, rnd);
        CHECK(!r.note.empty() && r.fee_factor < 1.0f);
        if (r.fee_factor == 0) bounced = true;
        else { shorted = true; CHECK(r.fee_factor >= 0.8f); }
    }
    CHECK(bounced && shorted);
    st.counter += 10;
    bool paid = false;
    for (auto& pend : st.pending) if (pend.event == "payback") pend.money = 100;
    if (auto a = gh::talk::before_next(w.lib, st, in, rnd)) paid = a->cash == 100 && !a->text.empty();
    CHECK(paid);
    CHECK(st.people["granny"].jobs >= 5);
    const auto met = gh::talk::met_people(w.lib, st);
    CHECK(!met.empty() && met[0].person->id == "granny");
}

TEST(talk_find_me_a_car_and_visitors) {
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    std::mt19937 gen(41);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    gh::talk::State st;
    st.counter = 50;
    std::vector<const gh::CarInfo*> pool;
    for (const auto& c : w.cars) if (c.id == 4 || c.id == 20) pool.push_back(&c);
    gh::talk::DressInput in;
    in.skill = 3;
    in.when.weather = "clear";
    in.value_of = [](int) { return 2000.0f; };
    std::optional<gh::talk::FindOffer> f;
    for (int i = 0; i < 400 && !f; ++i) { f = gh::talk::find_offer(w.lib, st, pool, in, rnd); st.last_find = -100; }
    CHECK(f.has_value());
    if (!f) return;
    CHECK(f->max_price >= 2000 && f->fee >= 150 && f->text.find('$') != std::string::npos);
    gh::talk::accept_find(st, *f);
    CHECK(st.wanted.active() && !gh::talk::find_offer(w.lib, st, pool, in, rnd));
    CHECK(gh::talk::find_handover_text(w.lib, st, in, rnd).find('$') != std::string::npos);
    CHECK(!gh::talk::find_expired_text(w.lib, st, in, rnd).empty() && !st.wanted.active());
    // Holiday visitors: once a year each, in their days; the legend once per career.
    gh::talk::When hw;
    hw.year = 2026; hw.month = 10; hw.day = 30;
    std::string v;
    for (int i = 0; i < 50 && v.empty(); ++i) v = gh::talk::visitor_due(st, hw, 2, rnd);
    CHECK(v == "halloween");
    st.holidays_done.insert("halloween-2026");
    for (int i = 0; i < 50; ++i) CHECK(gh::talk::visitor_due(st, hw, 2, rnd) != "halloween");
    CHECK(!gh::talk::visitor_cars("legend").empty());
}

TEST(talk_memory_in_the_save) {
    gh::Mechanic m;
    m.name = "Talky";
    m.talk = gh::talk::State{}.to_json();
    m.talk["n"] = 7;
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->talk.value("n", 0) == 7);
    gh::Mechanic old;  // a save from before: no talk at all
    old.name = "Old";
    auto o = gh::Mechanic::from_json(old.to_json());
    CHECK(o && !o->talk.is_object() && gh::talk::State::from_json(o->talk).counter == 0);
}

TEST(talk_people_json_adds_roles_and_variants_inherit) {
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    gh::talk::Library lib;
    gh::talk::Person a; a.id = "burgle"; a.roles = {"shady"};
    gh::talk::Person b; b.id = "burgle_2";
    lib.cast = {a, b};
    gh::talk::merge_people(nlohmann::json::parse(R"({"people":[{"id":"burgle","name":"Vinnie","roles":["burgle"]},
        {"id":"burgle_2","name":"Sal","age":"senior","roles":["burgle"]},{"id":"nobody_seen","roles":["x"]}]})"), w.pack, lib);
    CHECK(lib.cast.size() == 2);  // no pictures and not in the cast: left out
    const auto* p = lib.person("burgle");
    CHECK(p && p->name == "Vinnie" && p->has_role("shady") && p->has_role("burgle"));
    const auto* q = lib.person("burgle_2");
    CHECK(q && q->name == "Sal" && q->age == gh::talk::Age::senior && q->has_role("shady"));  // the variant says the shady lines too
}

TEST(talk_rigs_and_campers_have_their_own_lines) {
    CHECK(gh::talk::vehicle_group("rig") == "rig" && gh::talk::vehicle_group("rv") == "camper" && gh::talk::vehicle_group("trailer") == "camper");
    CHECK(gh::talk::vehicle_group("camper") == "camper" && gh::talk::vehicle_group("car") == "car" && gh::talk::vehicle_group("semi_trailer") == "rig");
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    for (const char* g : {"rig", "camper"}) {
        int n = 0;
        for (const auto& l : w.lib.lines("story")) {
            auto it = l.filter.find("vehicle");
            if (it != l.filter.end() && it->second.size() == 1 && it->second[0] == g) ++n;
        }
        CHECK(n >= 10);
    }
}

TEST(talk_north_pole_brings_the_sleigh) {  // Santa, Mrs. Claus and the elves: their own lines, only on the Sleigh
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    gh::talk::Library lib = w.lib;
    for (const auto& [id, role, age, sex] : std::vector<std::tuple<const char*, const char*, gh::talk::Age, char>>{
             {"santa", "santa", gh::talk::Age::senior, 'm'}, {"mrs_claus", "mrs_claus", gh::talk::Age::senior, 'f'},
             {"jingles", "elf", gh::talk::Age::young, 'm'}, {"elf_2", "elf", gh::talk::Age::adult, 'f'}}) {
        if (lib.person(id)) continue;  // the pack's people.json has them already
        gh::talk::Person p;
        p.id = id; p.name = id; p.call = id; p.age = age; p.sex = sex; p.kind = "story";
        p.roles = {role, "north_pole"};
        lib.cast.push_back(p);
    }
    // every category they're asked for at the counter has their own line, whatever the mood they come in with
    for (const char* id : {"santa", "mrs_claus", "jingles"}) {
        gh::talk::Ctx c;
        c.person = lib.person(id);
        CHECK(c.person != nullptr);
        if (!c.person) continue;
        c.age = c.person->age;
        c.when.month = 12; c.when.day = 20;
        gh::talk::State st;
        auto rnd = [] { return 0.5f; };
        for (const char* m : {"neutral", "happy", "excited", "smug", "worried", "panicked", "embarrassed", "sad", "crying", "exhausted", "angry", "unimpressed"}) {
            c.mood = m;
            const gh::talk::Line* l = gh::talk::pick_line(lib, st, "story", c, rnd);
            CHECK(l && l->file == "talk/northpole.txt");
        }
        for (const char* cat : {"greet", "back", "close"}) {
            const gh::talk::Line* l = gh::talk::pick_line(lib, st, cat, c, rnd);
            CHECK(l && l->file == "talk/northpole.txt");
        }
        for (const char* r : {"great", "good", "slow", "sloppy"}) {
            c.result = r;
            const gh::talk::Line* l = gh::talk::pick_line(lib, st, "thank", c, rnd);
            CHECK(l && l->file == "talk/northpole.txt");
        }
    }
    // a December Sleigh job: mostly one of them, now and then a townsperson who has it on loan; never a bounced check
    const gh::CarInfo* sleigh = nullptr;
    for (const auto& c : w.cars) if (c.id == gh::kSantaCarId) sleigh = &c;
    CHECK(sleigh != nullptr);
    if (!sleigh) return;
    gh::CarDef def;
    std::string err;
    CHECK(gh::load_cardef(w.pack, sleigh->folder, def, err));
    std::mt19937 gen(7);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    gh::talk::State st;
    std::set<std::string> who_came;
    std::string last;
    int same_twice = 0, dressed = 0, north = 0, loans = 0, loan_twists = 0;
    for (int i = 0; i < 120; ++i) {
        auto job = gh::make_random_job(w.book, def, rnd, {3, true, true, true, true});
        if (!job) continue;
        gh::talk::DressInput in;
        in.car = sleigh; in.kind_id = gh::kind_key(*sleigh); in.noun = gh::kind_profile(def).noun; in.skill = 3;
        in.when.month = 12; in.when.day = 18; in.when.weather = "snow"; in.def = &def; in.pack = &w.pack;
        if (!gh::talk::dress_job(lib, st, *job, in, rnd)) continue;
        ++dressed;
        const gh::talk::Person* p = lib.person(gh::talk::job_person(*job));
        CHECK(p != nullptr);
        CHECK(!gh::talk::job_flag(*job, "bad"));
        if (p && p->has_role("north_pole")) {
            ++north;
            CHECK(!job->talk.contains("then"));
            CHECK(gh::talk::job_mood(*job) != "shifty");
        } else if (p) {
            ++loans;  // a borrowed Sleigh, unless a follow-up or a referral tells its own story
            loan_twists += job->talk.value("twist", std::string()) == "sleigh_loan";
        }
        CHECK(job->request().find('{') == std::string::npos);
        if (p) { who_came.insert(p->id); same_twice += p->id == last; last = p->id; }
        gh::talk::Pickup pk;
        pk.seconds = gh::talk::expected_seconds(*job);
        gh::talk::pickup(lib, st, *job, pk, in, rnd);
    }
    CHECK(dressed >= 100);
    CHECK(north > dressed * 6 / 10 && loans > 0 && loan_twists * 2 >= loans);
    CHECK(who_came.size() >= 5);
    CHECK(same_twice <= 2);
    // other cars: before Christmas an elf now and then, with a present that went for a joyride; Santa and
    // Mrs. Claus never, and after the 24th nobody from the North Pole
    const gh::CarInfo* stang = nullptr;
    for (const auto& c : w.cars) if (c.id == 4) stang = &c;
    gh::CarDef sdef;
    if (!stang || !gh::load_cardef(w.pack, stang->folder, sdef, err)) { CHECK(false); return; }
    gh::talk::State st2;
    int errands = 0;
    for (int i = 0; i < 400; ++i) {
        auto job = gh::make_random_job(w.book, sdef, rnd, {3, true, true, true, true});
        if (!job) continue;
        gh::talk::DressInput in;
        in.car = stang; in.kind_id = gh::kind_key(*stang); in.noun = "car"; in.skill = 3;
        in.when.month = 12; in.when.day = i % 2 ? 18 : 26; in.when.weather = "snow"; in.def = &sdef; in.pack = &w.pack;
        if (!gh::talk::dress_job(lib, st2, *job, in, rnd)) continue;
        const gh::talk::Person* p = lib.person(gh::talk::job_person(*job));
        if (p && p->has_role("north_pole")) {
            ++errands;
            CHECK(p->has_role("elf") && in.when.day == 18);
            CHECK(job->talk.value("twist", std::string()) == "elf_errand");
            CHECK(!gh::talk::job_flag(*job, "bad"));
            CHECK(job->request().find("reindeer wake") == std::string::npos);
        }
    }
    CHECK(errands >= 1 && errands <= 30);  // about 1 in 20 December car jobs before Christmas
}

TEST(story_sleigh_jobs_show_their_own_people) {  // jobs 130-132: Jingles, Mrs. Claus, Santa (not borrowed regulars)
    std::ifstream in(gh::u8path(GH_SOURCE_DIR) / "data" / "story" / "chapter2.json", std::ios::binary);
    const auto story = nlohmann::json::parse(in);
    std::map<int, std::string> want = {{130, "jingles"}, {131, "mrs_claus"}, {132, "santa"}}, got;
    for (const auto& j : story.is_array() ? story : story.value("jobs", nlohmann::json::array()))
        if (want.count(j.value("id", -1))) got[j["id"].get<int>()] = j.value("person", std::string());
    CHECK(got == want);
    auto has = [](const std::string& f) { return f == "faces/people/santa/excited.jpg" || f == "faces/people/santa/happy.jpg" ||
                                                 f == "faces/people/santa/neutral.jpg"; };
    CHECK(gh::painted_for_person("santa", "jobs/random/joe-s.jpg", has, "excited") == "faces/people/santa/excited.jpg");
    CHECK(gh::painted_for_person("santa", "jobs/random/joe-h.jpg", has, "excited") == "faces/people/santa/happy.jpg");
    CHECK(gh::painted_for_person("santa", "jobs/random/joe-s.jpg", has) == "faces/people/santa/neutral.jpg");  // no worried: falls back
    CHECK(gh::painted_for_person("", "jobs/random/joe-s.jpg", has).empty());
    CHECK(gh::painted_for_person("nobody", "jobs/random/joe-s.jpg", has).empty());
    gh::Job j;
    j.id = 132; j.person = "santa"; j.person_mood = "excited";
    auto back = gh::job_from_json(gh::job_to_json(j));
    CHECK(back && back->person == "santa" && back->person_mood == "excited");
}

TEST(talk_customers_fit_their_vehicle) {
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    const gh::CarInfo* mustang = nullptr;
    for (const auto& c : w.cars) if (c.folder == "Mustang") mustang = &c;
    if (!mustang) { CHECK(false); return; }
    const auto tag = gh::talk::vehicle_tag(w.lib, mustang, "car");
    CHECK(tag.era == "classic" && tag.cls == "muscle" && tag.year == 1967);
    CHECK(gh::talk::age_fit(tag, gh::talk::Age::teen) <= 0.3f && gh::talk::age_fit(tag, gh::talk::Age::adult) > 0.3f);
    gh::CarInfo t = *mustang;  // a made-up 1915 tourer with no vehicles.txt row: era from the name, class from the editor
    t.folder = "test_model_t";
    t.name = "1915 Model T";
    auto tt = gh::talk::vehicle_tag(w.lib, &t, "car");
    CHECK(tt.era == "antique" && tt.cls == "family");
    t.cls = "luxury";
    t.year = 1928;
    tt = gh::talk::vehicle_tag(w.lib, &t, "car");
    CHECK(tt.era == "antique" && tt.cls == "luxury" && tt.year == 1928);
    // Who brings an antique in: mostly older people, and the odd young one explains with a twist.
    gh::CarDef def;
    std::string err;
    if (!gh::load_cardef(w.pack, mustang->folder, def, err)) { CHECK(false); return; }
    std::mt19937 gen(5);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    gh::talk::State st;
    int seniors = 0, young = 0, twists = 0, n = 0;
    for (int i = 0; i < 400; ++i) {
        auto job = gh::make_random_job(w.book, def, rnd, {3, true, true, true, true});
        if (!job) continue;
        gh::talk::DressInput in;
        in.car = &t;
        in.kind_id = "car";
        in.noun = "car";
        in.skill = 3;
        in.when.weather = "clear";
        in.def = &def;
        in.pack = &w.pack;
        if (!gh::talk::dress_job(w.lib, st, *job, in, rnd)) continue;
        ++n;
        const auto a = gh::talk::age_from(job->talk.value("age", std::string()));
        if (a == gh::talk::Age::senior) ++seniors;
        if (a == gh::talk::Age::teen || a == gh::talk::Age::young) ++young;
        if (job->talk.contains("twist")) {
            ++twists;
            CHECK(a && gh::talk::age_fit(tt, *a) <= 0.3f);
            CHECK(job->request().find('{') == std::string::npos);
        }
        st.people[job->talk.value("person", std::string())].jobs = 1;
        st.people[job->talk.value("person", std::string())].last = st.counter;
    }
    std::printf("  antique owners: %d seniors, %d young, %d twists of %d\n", seniors, young, twists, n);
    CHECK(n > 300 && seniors > young && twists >= 10);
}

TEST(talk_holiday_calendar) {  // the holidays the game knows, from the computer's date
    auto at = [](int y, int m, int d) { gh::talk::When w; w.year = y; w.month = m; w.day = d; return w.holiday(); };
    CHECK(at(2026, 2, 2) == "groundhog" && at(2026, 2, 3).empty());
    CHECK(at(2026, 2, 14) == "valentine" && at(2026, 3, 17) == "stpatrick");
    CHECK(at(2026, 4, 5) == "easter" && at(2026, 3, 30) == "easter" && at(2026, 4, 7).empty());  // Easter 2026: April 5
    CHECK(at(2027, 3, 28) == "easter" && at(2024, 3, 31) == "easter" && at(2025, 4, 20) == "easter");
    CHECK(at(2026, 5, 10) == "mothersday" && at(2026, 5, 4) == "mothersday" && at(2026, 5, 11).empty());
    CHECK(at(2026, 6, 21) == "fathersday" && at(2026, 6, 22).empty());
    CHECK(at(2026, 7, 4) == "july4" && at(2026, 10, 31) == "halloween" && at(2026, 11, 26) == "thanksgiving");
    CHECK(at(2026, 12, 25) == "christmas" && at(2027, 1, 1) == "newyear");
    // Settings "Holiday Events": Off means no holiday at all; Lines Only keeps the lines but no visitors
    gh::talk::set_holiday_mode(gh::talk::HolidayMode::off);
    CHECK(at(2026, 12, 25).empty() && at(2026, 10, 31).empty());
    gh::talk::State st;
    gh::talk::When hw; hw.year = 2026; hw.month = 10; hw.day = 31;
    auto one = [] { return 0.0f; };
    CHECK(gh::talk::visitor_due(st, hw, 3, one) != "halloween");
    gh::talk::set_holiday_mode(gh::talk::HolidayMode::lines);
    CHECK(at(2026, 10, 31) == "halloween");
    CHECK(gh::talk::visitor_due(st, hw, 3, one) != "halloween");
    gh::talk::set_holiday_mode(gh::talk::HolidayMode::full);
    CHECK(gh::talk::visitor_due(st, hw, 3, one) == "halloween");
    hw.month = 3; hw.day = 17;
    CHECK(gh::talk::visitor_due(st, hw, 3, one) == "stpatrick");
    for (const char* v : {"stpatrick", "easter", "mothersday", "fathersday"}) CHECK(!gh::talk::visitor_cars(v).empty());
    hw.month = 2; hw.day = 2;
    CHECK(gh::talk::visitor_due(st, hw, 3, one) == "groundhog");  // Weather Wally
    gh::Settings s;
    CHECK(s.holidays == "full");
    s.holidays = "lines";
    CHECK(gh::Settings::parse(s.to_text()).holidays == "lines");
    // every holiday has everyday lines, and each visitor has lines of its own
    auto& w = talk_world();
    if (!w.ok) return;
    for (const char* h : {"groundhog", "valentine", "stpatrick", "easter", "mothersday", "fathersday", "july4", "halloween",
                          "thanksgiving", "christmas", "newyear"}) {
        int n = 0;
        for (const auto& l : w.lib.lines("greet")) if (l.filter.count("holiday") && l.filter.at("holiday")[0] == h) ++n;
        for (const auto& l : w.lib.lines("story")) if (l.filter.count("holiday") && l.filter.at("holiday")[0] == h) ++n;
        if (n < 4) std::printf("  %s: %d lines\n", h, n);
        CHECK(n >= 4);
    }
    for (const char* v : {"stpatrick", "easter", "mothersday", "fathersday"}) {
        int n = 0;
        for (const auto& l : w.lib.lines("holiday")) if (l.filter.count("event") && l.filter.at("event")[0] == v) ++n;
        CHECK(n >= 3);
    }
}

TEST(talk_groundhog_day_comes_in_twice) {  // Weather Wally's job, then the very same job again, word for word
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    const gh::CarInfo* stang = nullptr;
    for (const auto& c : w.cars) if (c.id == 4) stang = &c;
    gh::CarDef def;
    std::string err;
    if (!stang || !gh::load_cardef(w.pack, stang->folder, def, err)) { CHECK(false); return; }
    std::mt19937 gen(11);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    gh::talk::State st;
    std::optional<gh::Job> job;
    for (int i = 0; i < 20 && !job; ++i) job = gh::make_random_job(w.book, def, rnd, {3, true, true, true, true});
    if (!job) { CHECK(false); return; }
    gh::talk::DressInput in;
    in.car = stang; in.kind_id = gh::kind_key(*stang); in.noun = "car"; in.skill = 3;
    in.when.year = 2027; in.when.month = 2; in.when.day = 2; in.when.weather = "snow"; in.def = &def; in.pack = &w.pack;
    CHECK(gh::talk::dress_visitor(w.lib, st, *job, "groundhog", in, rnd));
    if (w.lib.person("weather_wally")) CHECK(gh::talk::job_person(*job) == "weather_wally");
    CHECK(st.again.is_object());
    auto back = gh::talk::State::from_json(st.to_json());  // kept in the save until it comes in
    auto again = gh::talk::groundhog_again(back);
    CHECK(again && again->request() == job->request() && again->car_id == job->car_id);
    CHECK(again && gh::talk::job_person(*again) == gh::talk::job_person(*job));
    CHECK(!back.again.is_object() && !gh::talk::groundhog_again(back));  // only once
    CHECK(gh::talk::visitor_due(back, in.when, 3, [] { return 0.0f; }) != "groundhog");  // once a year
}

// Pop-up boxes stay readable (Fett): with big boxes on, every customer's request, damage line and thanks fits
// the job box in the standard letters, never the tiny ones.
TEST(talk_job_box_text_is_readable) {
    auto& w = talk_world();
    gh::AssetPack pack;
    if (!w.ok || !pack.open(assets_dir())) { CHECK(false); return; }
    gh::Fonts f;
    CHECK(f.load(pack));
    gh::Dialog::set_big(&f, 1.0f);
    const SDL_FRect tr = gh::Dialog::job("Job Request", "x", "", "Easy", "$1", "job", {"ok", "cancel"}).job_text_rect();
    CHECK(tr.w >= 300 && tr.h >= 180);
    std::mt19937 gen(5);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    gh::talk::State st;
    int n = 0, tiny = 0, most = 0;
    std::string worst;
    auto check = [&](const std::string& text) {
        std::vector<std::string> lines;
        const gh::BitmapFont& font = gh::Dialog::job_text(f, text + "\n\nHit OK to begin the job.", tr.w, tr.h, lines);
        if (&font != &f.standard) { ++tiny; worst = text; }
        most = std::max(most, int(lines.size()));
    };
    for (int i = 0; i < 1500; ++i) {
        gh::talk::When when;
        when.month = 1 + i % 12;
        when.day = 1 + (i * 7) % 28;
        when.hour = (i * 5) % 24;
        auto v = talk_visit(w, st, rnd, i % 5, when);
        if (!v) continue;
        ++n;
        for (const auto& ph : v->job.phases) check(ph.text);
        check(v->res.text);
    }
    std::printf("  %d jobs, most lines %d of %d\n", n, most, int(tr.h) / (f.standard.height() + 1));
    if (tiny) std::printf("  %d too long for the box, e.g. %s\n", tiny, worst.c_str());
    CHECK(n > 1000 && tiny == 0);
    gh::Dialog::set_big(nullptr, 1.0f);
}

// Message boxes grow to fit (big boxes): a long message (the chapter notes, Find Me a Car, 450 letters of talk)
// never needs more than the tallest box, so nothing runs past the frame.
TEST(talk_message_boxes_grow_to_fit) {
    gh::AssetPack pack;
    if (!pack.open(assets_dir())) { CHECK(false); return; }
    gh::Fonts f;
    CHECK(f.load(pack));
    std::string long_text;
    while (long_text.size() < 450) long_text += "Take good care of it, it was my grandpa's and he'd want it running again. ";
    for (float scale : {1.0f, 1.25f}) {
        f.set_scale(scale);
        gh::Dialog::set_big(&f, scale);
        for (const std::string& text : {std::string(gh::kChapter2Note), std::string(gh::kChapter3Note), long_text}) {
            for (auto style : {gh::Dialog::Style::game, gh::Dialog::Style::signin}) {
                gh::Dialog d = gh::Dialog::confirm(style, "A Title", text, "x");
                d.allow_skip();
                const SDL_FRect fr = d.frame();
                CHECK(fr.h < 400 && fr.y >= 0 && d.zoom() >= 1.0f);
                if (fr.h >= 400) std::printf("  scale %.2f, %zu letters: %.0fx%.0f\n", scale, text.size(), fr.w, fr.h);
                CHECK(fr.h * d.zoom() <= 472 && fr.w * d.zoom() <= 640);
                CHECK(d.buttons().front().rect.y + d.buttons().front().rect.h <= fr.y + fr.h);
            }
        }
        gh::Dialog::set_big(nullptr, scale);
        const gh::Dialog classic = gh::Dialog::message(gh::Dialog::Style::game, "A", "B");
        CHECK(classic.frame().w == 247 && classic.frame().h == 171 && classic.zoom() == 1.0f);  // Original sizes
    }
    f.set_scale(1.0f);
}


TEST(talk_customers_spot_holiday_parts) {  // holiday pick T2: antlers in December, antlers in July, a holiday sticker
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    CHECK(gh::talk::holiday_part_theme("Reindeer Antlers") == "christmas" && gh::talk::holiday_part_theme("Bunny Tail ") == "easter");
    CHECK(gh::talk::holiday_part_theme("Roof Rack").empty());
    std::mt19937 gen(7);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    gh::Job j;
    j.id = gh::kRandomJobId;
    j.start = {{0, 1, 1}, {0, 2, 1}};
    j.phases = {{0, "Fix it.", 0}, {1, "Fix it.", 0}, {2, "Thanks.", 1}};
    j.talk = {{"person", "granny"}, {"age", "senior"}, {"mood", "happy"}, {"car", "Mustang"}};
    int spotted = 0, december = 0;
    for (int i = 0; i < 20; ++i) {
        gh::talk::State st;
        gh::talk::DressInput in;
        in.when.weather = "snow";
        in.when.year = 2026; in.when.month = i % 2 ? 12 : 7; in.when.day = i % 2 ? 24 : 10;
        gh::talk::Pickup p;
        p.seconds = 300;
        if (i < 16) p.holiday_part = "Reindeer Antlers"; else p.holiday_decal = "Snowman";
        auto r = gh::talk::pickup(w.lib, st, j, p, in, rnd);
        CHECK(r.text.find('{') == std::string::npos);
        const bool says = r.text.find(i < 16 ? "antlers" : "Snowman") != std::string::npos ||
                          r.text.find("snowman") != std::string::npos || r.text.find("December") != std::string::npos ||
                          r.text.find("Christmas") != std::string::npos || r.text.find("holiday") != std::string::npos;
        spotted += says;
        december += i % 2 && i < 16 && r.text.find("not even December") != std::string::npos;
    }
    CHECK(spotted >= 16 && december == 0);  // never "it's not even December" on Christmas Eve
}

// Sell pile: someone now and then asks for a spare part in the pile, at a good price, never for a part kept safe.
TEST(talk_sell_pile_asks) {
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    std::mt19937 gen(3);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    gh::talk::State st;
    std::vector<gh::talk::PileItem> pile = {{"Carb", "car", 200, false}, {"Gold Chrome Rim", "car", 900, true}, {"Fork", "bike", 120, false}};
    gh::talk::When when;
    int asks = 0;
    std::set<std::string> texts;
    for (int i = 0; i < 200; ++i) {
        st.counter += 3;
        auto a = gh::talk::pile_ask(w.lib, st, pile, when, rnd);
        if (!a) continue;
        ++asks;
        CHECK(a->index == 0 || a->index == 2);  // the kept rim is never asked for
        const auto& it = pile[size_t(a->index)];
        CHECK(a->price >= it.worth * 0.8f - 5 && a->price <= it.worth * 0.95f + 5 && std::fmod(a->price, 5.0f) == 0);
        CHECK(a->text.find(it.part) != std::string::npos && a->text.find('$') != std::string::npos);
        CHECK(a->text.find('{') == std::string::npos && !a->sold.empty() && !a->kept.empty());
        texts.insert(a->text);
        const int again = st.last_pile;
        CHECK(!gh::talk::pile_ask(w.lib, st, pile, when, rnd));  // not twice in a row
        CHECK(st.last_pile == again);
    }
    CHECK(asks > 150 && texts.size() > 40);
    pile[0].keep = pile[2].keep = true;
    st.counter += 10;
    CHECK(!gh::talk::pile_ask(w.lib, st, pile, when, rnd));
    st.last_pile = 7;
    CHECK(gh::talk::State::from_json(st.to_json()).last_pile == 7);
}

TEST(talk_trade_lines) {  // trades (trades.h): offer, took, cash; goods offers; haggle ties (X2); pile swaps (X8)
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    std::mt19937 gen(12);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    gh::talk::State st;
    std::set<std::string> asks, goods, haggles, swaps;
    int visits = 0;
    for (int i = 0; i < 300; ++i) {
        auto v = talk_visit(w, st, rnd);
        if (!v) continue;
        ++visits;
        gh::talk::DressInput in;
        in.car = v->car;
        const auto t = gh::talk::trade_lines(w.lib, st, v->job, in, "Carburetor", "Mustang", "", rnd);
        CHECK(!t.ask.empty() && !t.took.empty() && !t.cash.empty());
        CHECK(t.ask.find("Carburetor") != std::string::npos && t.ask.find('{') == std::string::npos);
        asks.insert(t.ask);
        const auto g = gh::talk::trade_lines(w.lib, st, v->job, in, "can of Swap Meet Blue", "", "", rnd);
        CHECK(g.ask.find("Swap Meet Blue") != std::string::npos && g.ask.find("Mustang") == std::string::npos && g.ask.find('{') == std::string::npos);
        goods.insert(g.ask);
        const std::string h = gh::talk::haggle_trade_line(w.lib, st, v->job, in, "Fuel Pump", "Bronco", 120, rnd);
        CHECK(h.find("$120") != std::string::npos && h.find("Fuel Pump") != std::string::npos && h.find('{') == std::string::npos);
        haggles.insert(h);
        const auto person = v->job.talk.value("person", std::string());
        const auto s = gh::talk::pile_swap_line(w.lib, st, person, "Starter", "Malibu", "Flywheel", rnd);
        CHECK(s.ask.find("Starter") != std::string::npos && s.ask.find("Flywheel") != std::string::npos && !s.took.empty());
        CHECK(s.ask.find('{') == std::string::npos && s.took.find('{') == std::string::npos);
        swaps.insert(s.ask);
    }
    CHECK(visits > 200 && asks.size() > 15 && goods.size() > 6 && haggles.size() > 6 && swaps.size() > 4);
    CHECK(gh::talk::pile_swap_line(w.lib, st, "nobody_at_all", "Starter", "Malibu", "Flywheel", rnd).ask.empty());
}
