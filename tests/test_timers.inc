// Gap check picks (Fett, 2026-12-13): C2 Attach Glow and A2 Job Timers, both Settings switches that start Off/Normal.
#include <random>

#include "achievements.h"
#include "auction.h"
#include "career.h"
#include "gamemenu.h"
#include "settings.h"

namespace {
struct TimersGuard {  // every test leaves the timers on Normal
    ~TimersGuard() { gh::set_job_timers(gh::JobTimers::normal); }
};
}  // namespace

TEST(attach_glow_and_job_timers_settings) {
    gh::Settings s;
    CHECK(!s.attach_glow && s.job_timers == "normal" && !s.glow_on());  // off at first
    s.attach_glow = true;
    s.job_timers = "relaxed";
    auto b = gh::Settings::parse(s.to_text());
    CHECK(b.attach_glow && b.glow_on() && b.job_timers == "relaxed");
    std::vector<std::string> problems;
    auto bad = gh::Settings::parse("job_timers = fast\nattach_glow = maybe\n", &problems);
    CHECK(bad.job_timers == "normal" && !bad.attach_glow && problems.size() == 2);
    // Original mode: no glow and Normal timers whatever the file says; Owner mode: Normal timers
    b.original_game = true;
    CHECK(!b.glow_on() && b.timers_for(false) == "normal");
    b.original_game = false;
    CHECK(b.timers_for(true) == "normal" && b.timers_for(false) == "relaxed");
    // the Settings rows: Off -> On; Normal -> Relaxed -> Off -> Normal (and back the other way)
    gh::GameMenu m;
    gh::Settings t;
    CHECK(m.value_text("glow", t) == "Off" && m.change("glow", 1, t) == "glow" && t.attach_glow && m.value_text("glow", t) == "On");
    CHECK(m.value_text("timers", t) == "Normal");
    CHECK(m.change("timers", 1, t) == "timers" && t.job_timers == "relaxed" && m.value_text("timers", t) == "Relaxed");
    CHECK(m.change("timers", 1, t) == "timers" && t.job_timers == "off" && m.value_text("timers", t) == "Off");
    CHECK(m.change("timers", 1, t) == "timers" && t.job_timers == "normal");
    CHECK(m.change("timers", -1, t) == "timers" && t.job_timers == "off");
    // Job Timers sits on the Game tab, Attach Glow on Access: each tab's Reset puts its own back
    t.attach_glow = true;
    t.job_timers = "relaxed";
    m.reset_tab(2, t);
    CHECK(t.job_timers == "normal" && t.attach_glow);
    m.reset_tab(4, t);
    CHECK(!t.attach_glow);
    CHECK(gh::job_timers_from("relaxed") == gh::JobTimers::relaxed && gh::job_timers_from("off") == gh::JobTimers::off &&
          gh::job_timers_from("normal") == gh::JobTimers::normal && gh::job_timers_from("x") == gh::JobTimers::normal);
}

TEST(job_timers_deadlines) {
    TimersGuard guard;
    gh::CarDef small;
    gh::PartDef p;
    p.bolts.resize(40);
    small.parts = {p};
    gh::Job story;  // a story job: its minutes come from the file
    story.id = 207;
    story.extras.push_back({gh::Job::Extra::deadline, -1, -1, 25, 300});
    gh::Job random = story;
    random.id = gh::kRandomJobId;
    random.extras[0].minutes = 20;  // made with the timers of its day

    gh::set_job_timers(gh::JobTimers::normal);
    CHECK(gh::job_minutes(15, &small) == 15 && gh::job_minutes(20, nullptr) == 20);
    CHECK(gh::deadline_minutes(story, story.extras[0]) == 25 && gh::deadline_minutes(random, random.extras[0]) == 20);
    CHECK(gh::auction_pace() == 1.0f);
    CHECK(gh::extras_tip(story, 25 * 60) == 300 && gh::extras_tip(story, 26 * 60) == 0);

    gh::set_job_timers(gh::JobTimers::relaxed);
    CHECK(gh::job_minutes(15, &small) == 25);    // 22.5 to the nearest 5
    CHECK(gh::job_minutes(20, nullptr) == 30);
    CHECK(gh::deadline_minutes(story, story.extras[0]) == 40);    // 37.5 to the nearest 5
    CHECK(gh::deadline_minutes(random, random.extras[0]) == 20);  // already set when it was made
    CHECK(gh::extras_tip(story, 39 * 60) == 300 && gh::extras_tip(story, 41 * 60) == 0);
    CHECK(gh::auction_pace() == 1.5f);
    gh::Mechanic m;
    m.work_time = 60;
    const std::vector<gh::DecalDef> decals;
    CHECK(gh::extras_list(story, small, decals) == "Extras: Back within 40 minutes for a $300 tip.");
    CHECK(gh::extras_status(story, nullptr, m, small, decals).find("39:00 left") != std::string::npos);

    gh::set_job_timers(gh::JobTimers::off);
    CHECK(gh::deadline_minutes(story, story.extras[0]) == 0);       // story deadlines dropped
    CHECK(gh::deadline_minutes(random, random.extras[0]) == 20);    // a job already taken keeps its deadline
    CHECK(gh::extras_tip(story, 1) == 0 && gh::extras_list(story, small, decals).empty() &&
          gh::extras_status(story, nullptr, m, small, decals).empty());
    CHECK(gh::auction_pace() == 1.5f);
}

TEST(job_timers_badges_count_only_on_normal) {
    TimersGuard guard;
    gh::Job j;
    j.extras.push_back({gh::Job::Extra::deadline, -1, -1, 60, 50});
    gh::CarDef def;
    gh::Auto car(def);
    gh::Mechanic m;
    gh::set_job_timers(gh::JobTimers::relaxed);  // 90 minutes now; 25 is well under half, but not on Normal
    gh::note_job_paid(m, j, &car, 25 * 60, "dbuggy");
    CHECK(gh::stat(m, "half_time") == 0 && gh::stat(m, "extras_jobs") == 1);
    gh::note_job_paid(m, j, &car, 80 * 60, "dbuggy");  // in time on Relaxed: the streak goes on
    CHECK(gh::stat(m, "extras_streak") == 2);
    gh::set_job_timers(gh::JobTimers::off);  // no deadline at all: nothing to be late for
    gh::note_job_paid(m, j, &car, 500 * 60, "dbuggy");
    CHECK(gh::stat(m, "extras_streak") == 3 && gh::stat(m, "half_time") == 0);
    gh::set_job_timers(gh::JobTimers::normal);
    gh::note_job_paid(m, j, &car, 25 * 60, "dbuggy");
    CHECK(gh::stat(m, "half_time") == 1);
    int said = 0;
    for (const auto& b : gh::badges())
        if (std::string(b.id) == "ahead_of_schedule" || std::string(b.id) == "rush_hour")
            said += std::string(b.goal).find("(Job Timers: Normal)") != std::string::npos;
    CHECK(said == 2);
}

TEST(job_timers_off_asks_no_deadlines) {
    TimersGuard guard;
    gh::AssetPack pack;
    if (!pack.open(GH_DEFAULT_ASSETS)) return;
    gh::CarDef def;
    std::string err;
    if (!gh::load_cardef(pack, "bronco", def, err)) { CHECK(false); return; }
    const auto decals = gh::load_decals(pack);
    gh::CommentBook book;
    CHECK(gh::load_comments(pack, book));
    std::mt19937 g(4);
    std::uniform_real_distribution<float> U(0, 1);
    auto rnd = [&] { return U(g); };
    int on = 0, off = 0, relaxed_min = 1000;
    for (int pass = 0; pass < 3; ++pass) {
        gh::set_job_timers(pass == 0 ? gh::JobTimers::normal : pass == 1 ? gh::JobTimers::off : gh::JobTimers::relaxed);
        for (int n = 0; n < 400; ++n) {
            auto j = gh::make_random_job(book, def, rnd, {4, true, true, true});
            if (!j) continue;
            gh::add_extras(*j, def, decals, 4, rnd);
            for (const auto& e : j->extras)
                if (e.kind == gh::Job::Extra::deadline) {
                    if (pass == 0) ++on;
                    if (pass == 1) ++off;
                    if (pass == 2) relaxed_min = std::min(relaxed_min, e.minutes);
                }
        }
    }
    CHECK(on > 10 && off == 0);
    CHECK(relaxed_min >= 25 && relaxed_min < 1000);  // the shortest normal ask is 15 minutes; x1.5 to the nearest 5
}

TEST(auction_relaxed_pace) {
    float r = 0.5f;
    auto rnd = [&] { return r; };
    auto run = [&](float pace) {
        gh::Auction a;
        a.set_pace(pace);
        a.start(gh::Auction::Mode::selling, 2000, rnd);
        float t = 0;
        for (int i = 0; i < 4000 && a.open(); ++i) { a.tick(0.25f, rnd); t += 0.25f; }
        return std::pair<float, int>(t, a.price());
    };
    const auto normal = run(1.0f), slow = run(1.5f);
    CHECK(slow.first > normal.first * 1.4f);  // it takes about half as long again
    CHECK(slow.second == normal.second);      // and the floor pays the same
    gh::Auction a;
    a.set_pace(1.5f);
    CHECK(a.going() == gh::Auction::kGoing * 1.5f);
    a.set_pace(0.1f);
    CHECK(a.pace() == 1.0f);  // never faster than Normal
}
