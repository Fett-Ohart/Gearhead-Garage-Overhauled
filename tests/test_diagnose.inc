// Diagnose jobs (src/diagnose.*, gap check N5): a hidden fault, the symptom in the customer's words, the clues and
// what the hunt pays. Uses talk_world() from test_talk.inc.
#include "diagnose.h"
#include "achievements.h"
#include "gamemenu.h"
#include "settings.h"

namespace {
// Part names as said: some original names have a double space ("Tailgate  Right Door").
std::string one_space(std::string n) {
    for (size_t k; (k = n.find("  ")) != std::string::npos;) n.erase(k, 1);
    return n;
}

gh::PartDef diag_part(const char* name, gh::Region r, int special = 0) {
    gh::PartDef d;
    d.name = name;
    d.region = r;
    d.special = special;
    return d;
}

struct DiagMade { gh::Job job; gh::CarDef def; const gh::CarInfo* car = nullptr; };

std::optional<DiagMade> diag_make(TalkWorld& w, gh::talk::State& st, const gh::CarInfo& ci, int skill, const std::function<float()>& rnd) {
    DiagMade out;
    std::string err;
    if (!gh::load_cardef(w.pack, ci.folder, out.def, err) || out.def.parts.empty()) return std::nullopt;
    auto job = gh::make_random_job(w.book, out.def, rnd, {skill, true, true, true, true});
    if (!job) return std::nullopt;
    gh::talk::DressInput in;
    in.car = &ci;
    in.kind_id = gh::kind_key(ci);
    in.noun = gh::kind_profile(out.def).noun;
    in.skill = skill;
    in.when.weather = "clear";
    in.def = &out.def;
    in.pack = &w.pack;
    if (!gh::diag::make(*job, out.def, skill, w.lib, st, in, rnd)) return std::nullopt;
    if (!gh::talk::dress_job(w.lib, st, *job, in, rnd)) return std::nullopt;
    gh::diag::dress(*job, out.def, w.lib, st, in, rnd);
    out.job = *job;
    out.car = &ci;
    return out;
}

}  // namespace

TEST(diag_systems_and_sides_from_names) {
    using gh::Region;
    CHECK(gh::diag::system_of(diag_part("Starter Motor", Region::engine, 2)) == "starter");
    CHECK(gh::diag::system_of(diag_part("Alternator", Region::engine)) == "charging");
    CHECK(gh::diag::system_of(diag_part("Distributor", Region::engine)) == "ignition");
    CHECK(gh::diag::system_of(diag_part("Carb", Region::engine)) == "fuel");
    CHECK(gh::diag::system_of(diag_part("Cooling Fan", Region::engine)) == "cooling");
    CHECK(gh::diag::system_of(diag_part("Crankshaft", Region::engine)) == "engine");
    CHECK(gh::diag::system_of(diag_part("Left Muffler", Region::running_gear)) == "exhaust");
    CHECK(gh::diag::system_of(diag_part("Front Left Shock", Region::running_gear)) == "suspension");
    CHECK(gh::diag::system_of(diag_part("Steering Rod", Region::running_gear)) == "steering");
    CHECK(gh::diag::system_of(diag_part("Back Right Wheel", Region::running_gear)) == "wheels");
    CHECK(gh::diag::system_of(diag_part("Transmission", Region::running_gear)) == "driveline");
    CHECK(gh::diag::system_of(diag_part("Front Windshield", Region::body)) == "glass");
    CHECK(gh::diag::system_of(diag_part("Hood", Region::body)) == "body");
    CHECK(gh::diag::system_of(diag_part("Fuzzy Dice", Region::body)).empty());
    CHECK(gh::diag::system_of(diag_part("Back Left Tire Cover", Region::running_gear)).empty());
    gh::PartDef custom = diag_part("Performance Air Filter", Region::engine);
    custom.custom = true;
    CHECK(gh::diag::system_of(custom).empty());  // only stock parts go bad on these jobs
    CHECK(gh::diag::side_of("Front Left Wheel") == "front left");
    CHECK(gh::diag::side_of("B R Monster Shock") == "back right");
    CHECK(gh::diag::side_of("Left Shock") == "left");
    CHECK(gh::diag::side_of("Crankshaft").empty());
    CHECK(gh::diag::where_words("front left", Region::running_gear, false) == "the front left");
    CHECK(gh::diag::where_words("left", Region::running_gear, false) == "the left side");
    CHECK(gh::diag::where_words("", Region::engine, false) == "under the hood");
    CHECK(gh::diag::chance(0) == 0.0f && gh::diag::chance(3) > 0.0f);
}

TEST(diag_lines_cover_every_system) {
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    for (const auto& sys : gh::diag::systems()) {
        gh::talk::Ctx c;
        c.event = sys;
        int symptom = 0, hint = 0, listen = 0;
        for (const auto& l : w.lib.lines("diag_symptom")) symptom += gh::talk::fits(l, c);
        for (const auto& l : w.lib.lines("diag_hint1")) hint += gh::talk::fits(l, c);
        for (const auto& l : w.lib.lines("diag_listen")) listen += gh::talk::fits(l, c);
        if (symptom < 4 || hint < 1 || listen < 2) std::printf("  %s: %d symptom, %d hint, %d listen lines\n", sys.c_str(), symptom, hint, listen);
        CHECK(symptom >= 4);
        CHECK(hint >= 1);
        CHECK(listen >= 2);
    }
    for (const char* cat : {"diag_where", "diag_hint2", "diag_hint3", "diag_spot_on", "diag_ok", "diag_fumble"}) CHECK(w.lib.lines(cat).size() >= 4);
}

TEST(diag_jobs_hide_one_fair_fault) {
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    std::mt19937 gen(5);
    auto rnd = [&] { return float(gen() % 100000) / 100000.0f; };
    gh::talk::State st;
    int made = 0, vehicles = 0, two = 0;
    std::set<std::string> systems_seen;
    for (const auto& ci : w.cars) {
        if (ci.id == gh::kSantaCarId) continue;
        bool any = false;
        for (int k = 0; k < 4; ++k) {
            const int skill = 1 + k;
            auto d = diag_make(w, st, ci, skill, rnd);
            if (!d) continue;
            any = true;
            ++made;
            const gh::Job& j = d->job;
            CHECK(gh::diag::is_diag(j));
            CHECK(j.extras.empty());
            CHECK(!gh::talk::job_flag(j, "mystery"));
            CHECK(j.fee >= gh::kMinFee);
            CHECK(!j.request().empty());
            const auto& faults = j.diag["faults"];
            const bool chain = j.diag.contains("chain");
            CHECK(faults.size() == 1 || (faults.size() == 2 && skill >= 3) || (chain && skill >= 2 && faults.size() <= 3));
            two += faults.size() == 2;
            CHECK(j.diag.value("cands", 0) >= 1);
            CHECK(j.diag.value("cands", 0) <= (skill <= 2 && !j.diag.contains("mis") ? 4 : 30));
            CHECK(j.diag["hints"].size() == 3);
            // the car comes in with the fault looking Good, the job not done
            gh::Auto car(d->def);
            gh::setup_job_car(j, car);
            for (const auto& f : faults) {
                const int id = f["part"].get<int>();
                systems_seen.insert(f["sys"].get<std::string>());
                const gh::FittedPart* fp = car.find(id);
                CHECK(fp && fp->condition == 2);
                const gh::PartDef* pd = d->def.part(id);
                CHECK(pd && !pd->custom && !gh::diag::system_of(*pd).empty());
                CHECK(j.request().find(one_space(pd->name)) == std::string::npos);  // the request never names the part
            }
            CHECK(!gh::job_done(j, car));
            // the hunt: one wrong part (free), then the fault(s); a found fault shows what it really is
            gh::Job hunt = j;
            int wrong_id = -1;
            for (const auto& f : car.fitted()) {
                bool fault = false;
                for (const auto& ff : faults) fault = fault || ff["part"].get<int>() == f.id;
                const auto way = hunt.diag["way"].get<std::vector<int>>();
                if (!fault && std::find(way.begin(), way.end(), f.id) == way.end()) { wrong_id = f.id; break; }
            }
            if (wrong_id >= 0) {
                gh::FittedPart p{wrong_id, 3};
                CHECK(!gh::diag::on_pull(hunt, p, d->def).empty());
                CHECK(p.condition == 3);
                CHECK(gh::diag::wrong_pulls(hunt) == 1);
                gh::diag::on_pull(hunt, p, d->def);  // the same part again: still one
                CHECK(gh::diag::wrong_pulls(hunt) == 1);
            }
            for (const auto& f : faults) {
                gh::FittedPart p{f["part"].get<int>(), 2};
                CHECK(!gh::diag::on_pull(hunt, p, d->def).empty());
                CHECK(p.condition <= 1);
                car.find(p.id)->condition = 3;  // repaired and back on
            }
            CHECK(gh::diag::all_found(hunt));
            CHECK(gh::job_done(hunt, car));
            CHECK(!gh::diag::start_clue(hunt, 0, false).any);
            CHECK(gh::diag::dyno_factor(hunt) == 1.0f);
            const auto r = gh::diag::result(hunt);
            CHECK(r.cut == 0);
            CHECK(r.grade == (wrong_id >= 0 ? "ok" : "spot_on"));
            // saved and loaded with the job
            auto back = gh::job_from_json(gh::job_to_json(hunt));
            CHECK(back && gh::diag::is_diag(*back) && gh::diag::all_found(*back));
            gh::diag::reset(hunt);
            CHECK(!gh::diag::all_found(hunt) && gh::diag::wrong_pulls(hunt) == 0);
        }
        vehicles += any;
    }
    std::printf("  %d diagnose jobs on %d vehicles, %d with two faults, systems:", made, vehicles, two);
    for (const auto& s : systems_seen) std::printf(" %s", s.c_str());
    std::printf("\n");
    CHECK(vehicles >= int(w.cars.size()) / 2);
    CHECK(systems_seen.size() >= 10);
    CHECK(two > 0);
}

TEST(diag_clues_hints_and_pay) {
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    // a hand-made job: a hidden starter on the first car with one
    std::mt19937 gen(11);
    auto rnd = [&] { return float(gen() % 100000) / 100000.0f; };
    gh::talk::State st;
    int checked = 0;
    for (const auto& ci : w.cars) {
        if (checked >= 40) break;
        auto d = diag_make(w, st, ci, 2, rnd);
        if (!d) continue;
        ++checked;
        gh::Job j = d->job;
        if (j.diag.contains("chain")) continue;  // chains: their own test
        const std::string sys = j.diag["faults"][0]["sys"].get<std::string>();
        const auto clue = gh::diag::start_clue(j, 1, false);
        CHECK(clue.any);
        if (sys == "starter") CHECK(clue.r == gh::EngineStart::no_starter);
        if (sys == "ignition" || sys == "fuel") CHECK(clue.r == gh::EngineStart::false_start);
        if (sys == "brakes" || sys == "wheels" || sys == "body") CHECK(clue.r == gh::EngineStart::runs && !clue.line.empty());
        if (sys == "engine") CHECK(gh::diag::dyno_factor(j) < 0.9f);
        if (sys == "brakes") CHECK(gh::diag::dyno_factor(j) == 1.0f);
        // Job Help: one hint at first, two after a wrong pull or six minutes, all three (the part's name) later
        CHECK(gh::diag::hints_now(j, 0).size() == 1);
        CHECK(gh::diag::hints_now(j, 6 * 60).size() == 2);
        CHECK(gh::diag::hints_now(j, 15 * 60).size() == 3);
        const gh::PartDef* pd = d->def.part(j.diag["faults"][0]["part"].get<int>());
        if (pd && gh::diag::hints_now(j, 15 * 60).back().find(one_space(pd->name)) == std::string::npos)
            std::printf("  hint 3 '%s' misses '%s'\n", gh::diag::hints_now(j, 15 * 60).back().c_str(), pd->name.c_str());
        CHECK(pd && gh::diag::hints_now(j, 15 * 60).back().find(one_space(pd->name)) != std::string::npos);
        // four wrong pulls on a one-fault job: three paid, three quarters of the diagnosis pay gone
        int n = 0;
        const auto way = j.diag["way"].get<std::vector<int>>();
        for (const auto& p : d->def.parts) {
            if (n >= 4 || p.custom) continue;
            bool skip = std::find(way.begin(), way.end(), p.id) != way.end();
            for (const auto& f : j.diag["faults"]) skip = skip || f["part"].get<int>() == p.id;
            if (skip) continue;
            gh::FittedPart fp{p.id, 3};
            gh::diag::on_pull(j, fp, d->def);
            ++n;
        }
        if (n < 4 || j.diag["faults"].size() != 1 || j.diag.contains("mis")) continue;
        CHECK(gh::diag::hints_now(j, 0).size() == 3);
        const auto r = gh::diag::result(j);
        CHECK(r.grade == "fumble");
        CHECK(r.wrong == 4);
        CHECK(std::abs(r.cut - std::round(j.diag["bonus"].get<float>() * 0.75f)) < 0.5f);
        CHECK(r.cut < j.fee);
        gh::talk::DressInput in;
        in.car = &ci;
        in.kind_id = gh::kind_key(ci);
        in.def = &d->def;
        in.pack = &w.pack;
        CHECK(!gh::diag::pickup_line(j, w.lib, st, in, rnd).empty());
    }
    CHECK(checked >= 10);
}

TEST(diag_symptoms_stay_fresh) {  // the variety rule: a week of diagnose jobs hardly repeats a symptom
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    std::mt19937 gen(23);
    auto rnd = [&] { return float(gen() % 100000) / 100000.0f; };
    gh::talk::State st;
    std::map<std::string, int> seen;
    int made = 0, repeats = 0;
    for (int i = 0; made < 30 && i < 400; ++i) {
        const gh::CarInfo& ci = w.cars[gen() % w.cars.size()];
        if (ci.id == gh::kSantaCarId) continue;
        auto d = diag_make(w, st, ci, 3, rnd);
        if (!d) continue;
        ++made;
        for (const auto& p : d->job.phases)
            if (p.type == 1) { repeats += seen[p.text]++ > 0; break; }
    }
    std::printf("  %d diagnose jobs, %d repeated symptoms\n", made, repeats);
    CHECK(made >= 30);
    CHECK(repeats <= 2);
}

TEST(diag_misleading_symptoms_and_twists) {  // Fett's idea: it pulls left, but the brake is sticking
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    std::mt19937 gen(31);
    auto rnd = [&] { return float(gen() % 100000) / 100000.0f; };
    gh::talk::State st;
    const std::map<std::string, std::string> real = {{"mis_pull", "brakes"}, {"mis_click", "charging"}, {"mis_shake", "driveline"},
                                                     {"mis_clunk", "exhaust"}, {"mis_hot", "exhaust"}, {"mis_bog", "ignition"},
                                                     {"mis_squeal", "wheels"}};
    for (const auto& [mis, sys] : real) {
        setenv("GH_DIAG_MISLEAD", mis.c_str(), 1);
        std::optional<DiagMade> d;
        for (int i = 0; i < 200 && !d; ++i) {
            const gh::CarInfo& ci = w.cars[gen() % w.cars.size()];
            if (ci.id == gh::kSantaCarId) continue;
            d = diag_make(w, st, ci, 3, rnd);
            if (d && !d->job.diag.contains("mis")) d.reset();
        }
        if (!d) { std::printf("  no vehicle for %s\n", mis.c_str()); CHECK(false); continue; }
        gh::Job j = d->job;
        CHECK(j.diag["mis"] == mis);
        CHECK(j.diag["faults"].size() == 1);
        CHECK(j.diag["faults"][0]["sys"] == sys);
        const gh::PartDef* pd = d->def.part(j.diag["faults"][0]["part"].get<int>());
        CHECK(pd && j.request().find(one_space(pd->name)) == std::string::npos);
        CHECK(j.diag["hints"][1].get<std::string>().size() > 20);  // the tell rides with hint 2
        const auto clue = gh::diag::start_clue(j, 0, false);
        if (mis == "mis_click") CHECK(clue.r == gh::EngineStart::no_starter && !clue.line.empty());
        if (mis == "mis_bog") CHECK(clue.r == gh::EngineStart::false_start);
        if (mis == "mis_pull" || mis == "mis_squeal") CHECK(clue.r == gh::EngineStart::runs);
        // two free looks: two wrong parts still pays in full
        int n = 0;
        const auto way = j.diag["way"].get<std::vector<int>>();
        for (const auto& p : d->def.parts) {
            if (n >= 2 || p.custom || p.id == pd->id || std::find(way.begin(), way.end(), p.id) != way.end()) continue;
            gh::FittedPart fp{p.id, 3};
            gh::diag::on_pull(j, fp, d->def);
            ++n;
        }
        CHECK(gh::diag::result(j).cut == 0);
    }
    unsetenv("GH_DIAG_MISLEAD");
    // twists over many jobs: a part the last shop replaced comes in Excellent; cold ones fail only the first start
    int last_shop = 0, cold = 0, guess = 0;
    for (int i = 0; i < 300; ++i) {
        const gh::CarInfo& ci = w.cars[gen() % w.cars.size()];
        if (ci.id == gh::kSantaCarId) continue;
        auto d = diag_make(w, st, ci, 3, rnd);
        if (!d) continue;
        gh::Job j = d->job;
        guess += j.diag.contains("guess");
        if (j.diag.contains("last_shop")) {
            ++last_shop;
            gh::Auto car(d->def);
            gh::setup_job_car(j, car);
            const gh::FittedPart* f = car.find(j.diag["last_shop"].get<int>());
            CHECK(f && f->condition == 3);
            CHECK(j.request().find(d->def.part(f->id)->name) != std::string::npos);
        }
        if (j.diag.value("cold", false)) {
            ++cold;
            const auto first = gh::diag::start_clue(j, 0);
            const auto second = gh::diag::start_clue(j, 0);
            CHECK(first.any && second.any && second.r == gh::EngineStart::runs && !second.line.empty());
            auto back = gh::job_from_json(gh::job_to_json(j));
            CHECK(back && back->diag.value("warmed", false));
        }
    }
    std::printf("  twists: %d last shop, %d cold, %d sure guesses\n", last_shop, cold, guess);
    CHECK(last_shop > 0 && cold > 0 && guess > 0);
}

TEST(diag_chain_reactions_and_comebacks) {  // a bad radiator cooked the engine: fix only the engine and they come back
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    std::mt19937 gen(41);
    auto rnd = [&] { return float(gen() % 100000) / 100000.0f; };
    gh::talk::State st;
    int kinds = 0;
    for (const char* clue : {"chain_hot", "chain_drain", "chain_corner", "chain_heat", "chain_rich", "chain_lean", "chain_align"}) {
        setenv("GH_DIAG_CHAIN", clue, 1);
        std::optional<DiagMade> d;
        for (int i = 0; i < 200 && !d; ++i) {
            const gh::CarInfo& ci = w.cars[gen() % w.cars.size()];
            if (ci.id == gh::kSantaCarId) continue;
            d = diag_make(w, st, ci, 3, rnd);
            if (d && d->job.diag.value("chain", std::string()) != clue) d.reset();
        }
        if (!d) { std::printf("  no vehicle for %s\n", clue); continue; }
        ++kinds;
        gh::Job j = d->job;
        const auto& faults = j.diag["faults"];
        CHECK(faults.size() >= 2);
        CHECK(faults[0]["role"] == "root");
        CHECK(faults[faults.size() - 1]["role"] == "victim");
        CHECK(j.diag.value("root_bonus", 0.0f) > 0);
        gh::Auto car(d->def);
        gh::setup_job_car(j, car);
        CHECK(!gh::diag::root_fixed(j, car));
        // the victim comes off: wrecked, with a clue to what did it; the job can end with only that fixed
        const int victim = faults[faults.size() - 1]["part"].get<int>();
        gh::FittedPart vp{victim, 2};
        const std::string said = gh::diag::on_pull(j, vp, d->def);
        CHECK(vp.condition <= 1 && said.size() > 20);
        CHECK(gh::diag::required_found(j) && !gh::diag::all_found(j));
        CHECK(gh::diag::hints_now(j, 0).back() == j.diag["chain_line"].get<std::string>());
        car.find(victim)->condition = 3;
        CHECK(gh::job_done(j, car));
        CHECK(!gh::diag::root_fixed(j, car));
        // hunting the cause costs nothing: no wrong pulls once the victim is found
        for (const auto& p : d->def.parts) {
            if (p.custom) continue;
            bool f = false;
            for (const auto& x : faults) f = f || x["part"].get<int>() == p.id;
            if (f) continue;
            gh::FittedPart fp{p.id, 3};
            gh::diag::on_pull(j, fp, d->def);
            break;
        }
        CHECK(gh::diag::wrong_pulls(j) == 0);
        // missed the cause: they come back, everything to find, no fee, no second comeback
        gh::talk::DressInput in;
        in.car = d->car;
        in.kind_id = gh::kind_key(*d->car);
        in.def = &d->def;
        in.pack = &w.pack;
        auto back = gh::diag::comeback(j, w.lib, st, in, rnd);
        CHECK(back && back->fee == 0 && back->diag.value("comeback", false));
        CHECK(back && back->request().size() > 20);
        if (back) {
            CHECK(!gh::diag::comeback(*back, w.lib, st, in, rnd));
            CHECK(back->complete.size() == faults.size() + 1);
            auto again = gh::job_from_json(gh::job_to_json(*back));
            CHECK(again && again->diag.value("comeback", false));
            CHECK(!gh::diag::pickup_line(*back, w.lib, st, in, rnd).empty());
        }
        // found and fixed: no comeback needed
        for (const auto& x : faults) {
            gh::FittedPart fp{x["part"].get<int>(), 2};
            gh::diag::on_pull(j, fp, d->def);
            car.find(fp.id)->condition = 3;
        }
        CHECK(gh::diag::root_fixed(j, car));
    }
    unsetenv("GH_DIAG_CHAIN");
    std::printf("  %d of 7 chain kinds made\n", kinds);
    CHECK(kinds >= 5);
}

TEST(diag_harder_up_the_ranks) {  // Fett: less hinty as you go up
    auto& w = talk_world();
    if (!w.ok) { CHECK(false); return; }
    std::mt19937 gen(53);
    auto rnd = [&] { return float(gen() % 100000) / 100000.0f; };
    gh::talk::State st;
    int sides[5] = {0, 0, 0, 0, 0}, made[5] = {0, 0, 0, 0, 0}, tricky[5] = {0, 0, 0, 0, 0};
    for (int skill = 1; skill <= 4; ++skill)
        for (int i = 0; i < 400 && made[skill] < 40; ++i) {
            const gh::CarInfo& ci = w.cars[gen() % w.cars.size()];
            if (ci.id == gh::kSantaCarId) continue;
            auto d = diag_make(w, st, ci, skill, rnd);
            if (!d) continue;
            gh::Job j = d->job;
            ++made[skill];
            tricky[skill] += j.diag.contains("mis") || j.diag.contains("chain");
            for (const auto& f : j.diag["faults"]) if (!f["side"].get<std::string>().empty()) { ++sides[skill]; break; }
            // hints open later up the ranks; the top rank never names the part and Start Engine says nothing
            const auto h = gh::diag::hints_now(j, 7 * 60);
            if (skill == 1) CHECK(h.size() >= 2);
            if (skill == 4) {
                CHECK(h.size() == 1);
                CHECK(gh::diag::start_clue(j, 0, false).line.empty());
                for (const auto& f : j.diag["faults"])
                    if (const gh::PartDef* pd = d->def.part(f["part"].get<int>()))
                        CHECK(j.diag["hints"][2].get<std::string>().find(one_space(pd->name)) == std::string::npos);
            }
        }
    std::printf("  side told: novice %d/%d, mekada %d/%d; tricky: novice %d, handy %d, expert %d, mekada %d\n", sides[1], made[1],
                sides[4], made[4], tricky[1], tricky[2], tricky[3], tricky[4]);
    CHECK(sides[4] == 0);
    CHECK(tricky[1] == 0);
    CHECK(tricky[4] > tricky[2] / 2);
    CHECK(made[1] >= 30 && made[4] >= 30);
}

TEST(diag_hard_solves_and_rare_rewards) {
    gh::Job j;
    j.fee = 400;
    j.diag = {{"faults", nlohmann::json::array({{{"part", 5}, {"cond", 0}, {"sys", "brakes"}, {"side", ""}, {"where", "x"}, {"role", "fault"}}})},
              {"found", nlohmann::json::array({5})}, {"wrong", nlohmann::json::array()}, {"way", nlohmann::json::array()},
              {"bonus", 100}, {"skill", 3}, {"mis", "mis_pull"}, {"hints", {"a", "b", "c"}}};
    CHECK(gh::diag::hard_solve(j, 60, nullptr));
    CHECK(!gh::diag::hard_solve(j, 20 * 60, nullptr));  // waited for the hints
    gh::Job easy = j;
    easy.diag["skill"] = 2;
    CHECK(!gh::diag::hard_solve(easy, 60, nullptr));
    easy = j;
    easy.diag.erase("mis");
    CHECK(!gh::diag::hard_solve(easy, 60, nullptr));
    // the odds: nothing most of the time, then tips, stickers and colors, the title rarely; each one only once
    CHECK(gh::diag::hard_reward(j, {}, {}, {}, 0.5f, 0).kind.empty());
    CHECK(gh::diag::hard_reward(j, {}, {}, {}, 0.01f, 0).kind == "title");
    CHECK(gh::diag::hard_reward(j, {}, {}, {gh::diag::kWhispererTitle}, 0.01f, 0).kind == "car");
    CHECK(gh::diag::hard_reward(j, {}, {}, {}, 0.04f, 0).kind == "decal");
    CHECK(gh::diag::hard_reward(j, {"decal:shop_doctor"}, {}, {}, 0.04f, 0).kind == "paint");
    CHECK(gh::diag::hard_reward(j, {"decal:shop_doctor"}, {"stethoscope_silver", "check_engine_amber"}, {}, 0.04f, 0).kind == "tip");
    const auto tip = gh::diag::hard_reward(j, {}, {}, {}, 0.12f, 0);
    CHECK(tip.kind == "tip" && tip.cash == 200);
    CHECK(gh::extra_paint_index("stethoscope_silver") >= 0 && gh::extra_paint_index("check_engine_amber") >= 0);
}

TEST(diag_titles_are_never_taken_away) {  // Fett: a rare title stays on show when a more common one comes later
    gh::Mechanic m;
    m.titles = {"Pit Crew Legend"};
    CHECK(gh::title_on_show(m) == "Pit Crew Legend");
    m.titles.push_back(gh::diag::kWhispererTitle);
    CHECK(gh::title_on_show(m) == gh::diag::kWhispererTitle);
    m.titles.push_back("Legends Mechanic");  // newer but more common: the rare one stays
    CHECK(gh::title_on_show(m) == gh::diag::kWhispererTitle);
    m.shown_title = "Pit Crew Legend";  // the player's own pick wins
    CHECK(gh::title_on_show(m) == "Pit Crew Legend");
    m.shown_title = "Not Earned";
    CHECK(gh::title_on_show(m) == gh::diag::kWhispererTitle);
    CHECK(m.titles.size() == 3);
    m.shown_title = "Pit Crew Legend";
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->shown_title == "Pit Crew Legend" && back->titles.size() == 3);
}

TEST(diag_titles_explained_and_secrets_counted) {  // Fett: Records says how each title came, Rare / Secret + congrats
    gh::Mechanic m;
    CHECK(gh::earn_title(m, "Pit Crew Legend", gh::story_title_how(31), "Dec 1 2026"));
    CHECK(!gh::earn_title(m, "Pit Crew Legend", "again", "Dec 2 2026") && m.titles.size() == 1);  // once, never twice
    CHECK(gh::earn_title(m, gh::diag::kWhispererTitle, "A rare reward for cracking a hard diagnose job", "Dec 3 2026"));
    CHECK(gh::earn_title(m, "Legends Mechanic", "", "Dec 4 2026"));
    const auto a = gh::title_info(m, "Pit Crew Legend");
    CHECK(a.how == "Finished a Chapter 1 story job" && a.date == "Dec 1 2026" && !a.rare && !a.secret && a.note.empty());
    const auto w = gh::title_info(m, gh::diag::kWhispererTitle);
    CHECK(w.rare && !w.secret && w.note.find("Congratulations") != std::string::npos && w.how.find("diagnose") != std::string::npos);
    const auto l = gh::title_info(m, "Legends Mechanic");  // its badge is a secret one
    CHECK(l.secret && !l.rare && l.note.find("Congratulations") != std::string::npos && l.how == "Fixed the car of a racing legend");
    CHECK(gh::story_title_how(205) == "Finished a Chapter 3 story job" && gh::story_title_how(266) == "Finished a Chapter 5 story job");
    auto back = gh::Mechanic::from_json(m.to_json());  // how and when are kept with the save
    CHECK(back && gh::title_info(*back, "Pit Crew Legend").date == "Dec 1 2026");
    // secrets: every secret badge counts, the line says found and left
    gh::Mechanic sm;
    const auto c0 = gh::secret_count(sm);  // + 2 farm secrets (Old Friend, Mower Madness)
    CHECK(c0.found == 0 && c0.total == 18);
    sm.stats["diag_sherlock"] = 1;
    gh::BadgeFacts f;
    const auto got = gh::award_badges(sm, f, "Dec 5 2026");
    CHECK(got.size() == 1 && std::string(gh::badges()[size_t(got.front())].id) == "sherlock" && gh::badges()[size_t(got.front())].secret);
    CHECK(gh::secret_line(sm) == "Secret 1 of 18 found, 17 left.");
    // the diagnose badges
    gh::Mechanic d;
    d.stats = {{"diag_spot_on", 10}, {"diag_not_fooled", 5}, {"diag_root", 5}, {"diag_best_streak", 25}};
    gh::award_badges(d, f, "Dec 5 2026");
    for (const char* id : {"good_ear", "master_diagnostician", "not_fooled", "root_cause", "no_comebacks"}) CHECK(gh::badge_earned(d, id));
    CHECK(!gh::badge_earned(d, "sherlock"));
    // the Titles tab: newest first, a click wears one, a click on the worn one goes back to the best earned
    gh::GameMenu menu;
    gh::GameMenu::Records r;
    r.titles = {{"Legends Mechanic", "Fixed the car of a racing legend", "Dec 4 2026", "Secret!", false, true, false},
                {"The Car Whisperer", "A rare reward", "Dec 3 2026", "Rare!", true, false, true},
                {"A", "x", "", "", false, false, false}, {"B", "x", "", "", false, false, false}, {"C", "x", "", "", false, false, false}};
    menu.set_records(r, true);
    menu.open_records(gh::GameMenu::Look::game);
    gh::Settings s;
    auto click = [&](const std::string& id) {
        for (const auto& sp : menu.spots())
            if (sp.id == id) { menu.mouse_down(sp.rect.x + 2, sp.rect.y + 2); return menu.mouse_up(sp.rect.x + 2, sp.rect.y + 2, s); }
        return std::string("none");
    };
    auto has = [&](const std::string& id) { for (const auto& sp : menu.spots()) if (sp.id == id) return true; return false; };
    CHECK(click("tab3") == "scroll" && menu.records_tab() == gh::GameMenu::kTitlesTab);
    CHECK(has("title0") && has("title3") && !has("title4"));  // four a page
    CHECK(click("title0") == "title:Legends Mechanic" && click("title1") == "title:");
    CHECK(click("tnext") == "scroll" && has("title4") && !has("title0"));
    for (const auto& sp : menu.spots()) {
        const SDL_FRect g = menu.frame();
        CHECK(sp.rect.x >= g.x && sp.rect.y >= g.y && sp.rect.x + sp.rect.w <= g.x + g.w && sp.rect.y + sp.rect.h <= g.y + g.h);
    }
}
