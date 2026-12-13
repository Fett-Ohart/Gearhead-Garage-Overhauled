// gh_talk: the Enhanced customer talk outside the game.
//   gh_talk <assets> check                 every line through the C8 checker
//   gh_talk <assets> sample <n> <seed>     n full customer visits as JSON lines (the phone review page)
//   gh_talk <assets> week <jobs> <seed>    a week of play: repeats per person and shop-wide
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include <set>

#include "assets.h"
#include "career.h"
#include "cardef.h"
#include "decals.h"
#include "jobgen.h"
#include "kinds.h"
#include "talk.h"

using namespace gh;

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "usage: gh_talk <assets> check|sample|week ...\n"); return 2; }
    AssetPack pack;
    if (!pack.open(argv[1])) { std::fprintf(stderr, "%s\n", pack.error().c_str()); return 2; }
    load_kind_profiles(pack);
    CommentBook book;
    if (!load_comments(pack, book)) { std::fprintf(stderr, "no comments.txt\n"); return 2; }
    talk::Library lib;
    std::string err;
    if (!talk::load_library(pack, book, lib, err)) { std::fprintf(stderr, "library: %s\n", err.c_str()); return 1; }
    const std::string cmd = argv[2];
    if (cmd == "check") {
        auto bad = talk::check_library(lib);
        for (const auto& b : bad) std::printf("%s\n", b.c_str());
        std::printf("%zu lines, %zu people, %zu problems\n", lib.size(), lib.cast.size(), bad.size());
        return bad.empty() ? 0 : 1;
    }
    const int n = argc > 3 ? std::atoi(argv[3]) : 20;
    std::mt19937 gen(argc > 4 ? unsigned(std::atoi(argv[4])) : 1u);
    std::uniform_real_distribution<float> uni(0.0f, 0.99999f);
    auto rnd = [&] { return uni(gen); };
    auto cars = list_cars(pack);
    std::vector<const CarInfo*> pool;
    for (const auto& c : cars) if (c.id != kSantaCarId && c.id < 1000 || c.kind == VehicleKind::bike) pool.push_back(&c);
    const auto decals = load_decals(pack);
    talk::State st;
    std::map<std::string, std::vector<std::string>> heard;  // week: every request + thank per person
    int repeats = 0, shop_repeats = 0, visits = 0;
    std::map<std::string, int> seen_people;
    for (int i = 0; i < n; ++i) {
        const CarInfo* ci = pick_vehicle(pool, rnd(), rnd());
        CarDef def;
        if (!ci || !load_cardef(pack, ci->folder, def, err) || def.parts.empty()) continue;
        JobTuning tune{3, true, true, true, true};
        auto job = make_random_job(book, def, rnd, tune);
        if (!job) continue;
        talk::DressInput in;
        in.car = ci;
        in.kind_id = kind_key(*ci);
        in.noun = kind_profile(def).noun;
        in.skill = 3;
        in.when = talk::When::now();
        in.when.month = 1 + int(rnd() * 12);
        in.when.day = 1 + int(rnd() * 28);
        in.when.hour = int(rnd() * 24);
        in.when.weather = talk::When::weather_for(in.when.year, in.when.month, in.when.day);
        in.def = &def;
        in.pack = &pack;
        in.lot = {"Torino", "Bronco"};
        if (!talk::dress_job(lib, st, *job, in, rnd)) continue;
        add_extras(*job, def, decals, 3, rnd, [&](const std::string& k, const std::map<std::string, std::string>& sl, const std::string& line) {
            return talk::extra_line(lib, st, *job, k, sl, line, rnd);
        });
        talk::mood_deal(lib, st, *job, in, rnd);
        talk::Pickup p;
        p.seconds = int(float(talk::expected_seconds(*job)) * (0.4f + 2.0f * rnd()));
        p.paint_in = 3;
        p.paint_out = rnd() < 0.15f ? int(rnd() * 27) : 3;
        p.upgrades = rnd() < 0.1f ? 1 : 0;
        auto res = talk::pickup(lib, st, *job, p, in, rnd);
        const std::string who = talk::job_person(*job);
        ++visits;
        ++seen_people[who];
        if (cmd == "sample") {
            nlohmann::json o;
            o["person"] = who;
            o["age"] = job->talk.value("age", "");
            o["mood"] = talk::job_mood(*job);
            o["car"] = job->talk.value("car", "");
            o["vehicle"] = in.kind_id;
            std::vector<std::string> flags;
            for (const char* f : {"plain", "rush", "haggle", "call", "bad", "mystery", "back", "follow", "then"})
                if (job->talk.contains(f) && job->talk[f] != false) flags.push_back(f == std::string("follow") ? "follow:" + job->talk[f].get<std::string>() :
                                                                                  f == std::string("then") ? "then:" + job->talk[f].get<std::string>() : f);
            o["flags"] = flags;
            o["request"] = job->request();
            std::vector<std::string> hints;
            for (auto* h : job->hints()) hints.push_back(h->text);
            if (job->talk.value("mystery", false)) o["hints"] = hints;
            o["fee"] = job->fee;
            o["result"] = res.result;
            o["pickup_mood"] = res.mood;
            o["thanks"] = res.text;
            if (!res.note.empty()) o["note"] = res.note;
            o["season"] = in.when.season();
            std::printf("%s\n", o.dump().c_str());
        } else {
            for (const std::string& t : {job->request(), res.text}) {
                // sentence-level repeats for this person
                size_t a = 0;
                while (a < t.size()) {
                    size_t b = t.find_first_of(".!?", a);
                    std::string s = t.substr(a, b == std::string::npos ? std::string::npos : b - a + 1);
                    a = b == std::string::npos ? t.size() : b + 1;
                    while (!s.empty() && s[0] == ' ') s.erase(0, 1);
                    if (s.size() < 25) continue;
                    auto& v = heard[who];
                    if (std::find(v.begin(), v.end(), s) != v.end()) ++repeats;
                    v.push_back(s);
                }
            }
        }
    }
    if (cmd == "week") {
        int most = 0;
        for (auto& [k, v] : seen_people) most = std::max(most, v);
        std::printf("visits %d, people %zu, most visits by one person %d, lines a person said twice %d (sentences %d)\n", visits,
                    seen_people.size(), most, st.repeats, repeats);
        for (const auto& [k, v] : st.repeat_cats) std::printf("  %s %d\n", k.c_str(), v);
        (void)shop_repeats;
    }
    return 0;
}
