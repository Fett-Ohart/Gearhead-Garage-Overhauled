// Career bot (gap check P1): plays whole Enhanced careers without a screen, using the game's own story, job, skill,
// calendar, bills and bay rules, and reports where a career stalls and how money and rank move over time.
// What it does each step: the next story job when the story is ready for one (story_next + story_ready, specials
// now and then), else a random customer from the pool the game would use. Work is costed like tools/pacesim.cpp
// (parts the job needs at catalog or repair price; story jobs from Chapter 2 on at the fee / 2.2) and timed at
// 10 s per part plus 1.5 s per bolt (the original story, 217 parts, plays in about an hour), which drives the shop calendar, bills and Owner-mode trouble. It builds a bay
// when it has three times the price and the rank. Not modeled: auctions, flips, the lot, trades, crew, hauling.
//
// Hired crew (crew.h) are in: replies weekly, fair asks hired into free bays, their jobs, shares, parts and slip-ups.
// Usage: gh_careerbot <asset pack> [careers=20] [owner=0] [december=0] [crew=1]
// Exit code 1 when any career stalls (a dead end), so it can run after every merge.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "assets.h"
#include "autocar.h"
#include "bills.h"
#include "calendar.h"
#include "cardef.h"
#include "career.h"
#include "crew.h"
#include "jobgen.h"
#include "jobs.h"
#include "mechanic.h"
#include "shopbays.h"
#include "shopplans.h"
#include "upgrades.h"

using namespace gh;

namespace {

struct Milestone {
    const char* what;
    double hours = -1, cash = 0;
    int jobs = 0;
};

struct Career {
    std::vector<Milestone> marks;
    std::vector<std::string> problems;
    int jobs = 0, random_jobs = 0, story_jobs = 0, bays_built = 0, late_notices = 0, power_cuts = 0, seized = 0,
        fresh_starts = 0, last_chances = 0, hires = 0, crew_left = 0, crew_jobs = 0;
    double crew_paid = 0, crew_yours = 0, crew_parts = 0;
    bool game_over = false;
    double low_cash = 1e9, peak_cash = 0;
    std::map<int, double> cash_at_hour;  // every hour of play
};

double hours(const Mechanic& m) { return m.work_time / 3600.0; }

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) { std::puts("usage: gh_careerbot <asset pack> [careers] [owner] [december]"); return 2; }
    AssetPack pack;
    if (!pack.open(argv[1])) { std::printf("can't open %s\n", argv[1]); return 2; }
    const int careers = argc > 2 ? std::max(1, std::atoi(argv[2])) : 20;
    const bool owner = argc > 3 && std::atoi(argv[3]);
    const bool december = argc > 4 && std::atoi(argv[4]);
    const bool with_crew = !(argc > 5 && std::atoi(argv[5]) == 0);  // 5th arg 0: no hired crew
    set_parts_kit(true);
    CommentBook book;
    load_comments(pack, book);
    const auto cars = list_cars(pack);
    std::map<int, CarDef> defs;
    for (const auto& c : cars) {
        CarDef d;
        std::string e;
        if (load_cardef(pack, c.folder, d, e)) defs[c.id] = std::move(d);
    }
    std::vector<Job> jobs = load_jobs(pack);  // the original 31, then the story chapters, as the game loads them
    {
        std::string err;
        if (!load_story(pack, cars, jobs, err)) { std::printf("story: %s\n", err.c_str()); return 2; }
    }
    std::printf("career bot: %d %s careers, %zu story jobs, %zu vehicles%s\n", careers, owner ? "Owner" : "Standard",
                jobs.size(), cars.size(), december ? ", in December" : "");

    // which chapter a story job belongs to, for the milestones
    auto chapter_of = [](int id) {
        if (id < kChapter2First) return 1;
        if (chapter3_job(id)) return 3;
        if (chapter4_job(id)) return 4;
        if (chapter5_job(id) || chapter5_special(id)) return 5;
        return 2;
    };
    auto story_left = [&](const Mechanic& m, int chapter) {
        int n = 0;
        for (const auto& j : jobs)
            if (!j.special && !is_december_job(j.id) && !holiday_job(j.id) && chapter_of(j.id) == chapter && !m.job_done(j.id)) ++n;
        return n;
    };

    std::vector<Career> all;
    int stalled = 0;
    for (int run = 0; run < careers; ++run) {
        std::mt19937 g(unsigned(run * 7919 + 17));
        std::uniform_real_distribution<float> U(0, 1);
        JobRandom rnd = [&] { return U(g); };
        Career c;
        Mechanic m;
        m.name = "Bot";
        m.owner = owner;
        cal::clear_hooks();
        cal::on_new_day([&](Mechanic& mm, int d) {
            for (const auto& e : bills::day(mm, d, mm.chapter2_opened, false)) {
                switch (e.kind) {
                case bills::Kind::late_notice: ++c.late_notices; break;
                case bills::Kind::power_cut: ++c.power_cuts; break;
                case bills::Kind::seize_car: ++c.seized; bills::seized(mm, 0); break;
                case bills::Kind::fresh_start: ++c.fresh_starts; bills::fresh_start(mm); break;
                case bills::Kind::last_chance: ++c.last_chances; bills::last_chance(mm); break;
                case bills::Kind::sell_off:
                    while (bills::sell_newest_bay(mm) > 0 && !bills::cover_debt(mm)) {}
                    if (!bills::cover_debt(mm)) c.game_over = true;
                    break;
                case bills::Kind::game_over: c.game_over = true; break;
                default: break;
                }
            }
        });
        // Hired crew (shop growth phase 2): the paper's replies each week; a sensible player hires a fair ask into a
        // free bay, says yes to raises, and lets nobody go.
        cal::on_new_week([&](Mechanic& mm, int d) {
            if (!with_crew || mm.bays < 2) return;
            crew::weekly_ads(mm, d, false, std::min(1.0f, float(c.jobs) / 60.0f), december, rnd);
            const auto ads = crew::ads(mm);
            for (size_t k = 0; k < ads.size(); ++k)
                if (ads[k].ask <= crew::fair_share(ads[k].who.rank) + 0.05f && crew::hire(mm, k, d)) { ++c.hires; break; }
            for (const auto& id : crew::weekly(mm, d, rnd)) { crew::leave(mm, id, "moved on", d); ++c.crew_left; }
            for (const auto& id : crew::retiring(mm, d)) { crew::leave(mm, id, "retired", d); ++c.crew_left; }
        });
        // A hire's next job: a plain random customer at their rank, parts bought up front.
        auto crew_start = [&](Mechanic& mm, int bay, const Staff& who) {
            std::vector<const CarInfo*> pool = random_job_pool(cars, std::min(who.rank, mm.skill), true, december);
            pool.erase(std::remove_if(pool.begin(), pool.end(), [&](const CarInfo* ci) { return !vehicle_open(*ci, mm) || !defs.count(ci->id); }), pool.end());
            const CarInfo* ci = pick_vehicle(pool, U(g), U(g));
            if (!ci) return;
            JobTuning t{std::min(who.rank, 4), true, true, true};
            auto j = make_random_job(book, defs[ci->id], rnd, t);
            if (!j) return;
            const crew::JobSize size = crew::job_size(*j, defs[ci->id]);
            c.crew_parts += size.cost;
            crew::start_work(mm, bay, j->fee, size);
        };
        auto crew_second = [&](Mechanic& mm) {
            for (Staff* s : crew::crew(mm))
                if (s->bay > 0 && crew::work(mm, s->bay).bay < 0) crew_start(mm, s->bay, *s);
            for (const auto& st : crew::tick(mm, 0, rnd)) {
                if (st.botched) { mm.cash -= st.botch_cost; c.crew_parts += st.botch_cost; continue; }
                const float fee = crew::work(mm, st.bay).fee;
                const auto p = crew::job_paid(mm, st.bay, fee);
                if (p.asks_raise)
                    if (Staff* s = crew::in_bay(mm, st.bay)) s->share = std::max(s->share, crew::fair_share(s->rank));
                float yours = p.yours;
                bills::on_fee(mm, yours);
                mm.cash += yours;
                c.crew_paid += p.theirs;
                c.crew_yours += yours;
                ++c.crew_jobs;
            }
        };
        std::map<std::string, bool> marked;
        auto mark = [&](const char* what) {
            if (marked[what]) return;
            marked[what] = true;
            c.marks.push_back({what, hours(m), m.cash, c.jobs});
        };
        int since_story = 0, idle_story = 0;
        const int kMaxJobs = 4000;
        for (int step = 0; step < kMaxJobs && !c.game_over; ++step) {
            // --- pick the job, as the game does
            int gate_act = -1;
            const Job* sj = story_next(jobs, m, cars, true, december, &gate_act);
            if (sj && !story_ready(m, *sj)) sj = nullptr;
            if (sj && sj->id >= kChapter2First && !is_december_job(sj->id) && !chapter3_job(sj->id) && !chapter4_job(sj->id) &&
                !chapter5_job(sj->id) && !m.chapter2_opened) m.chapter2_opened = true;
            if (sj && chapter3_job(sj->id)) m.chapter3_opened = true;
            if (sj && chapter4_job(sj->id)) m.chapter4_opened = true;
            if (sj && chapter5_job(sj->id) && !m.chapter5_opened) {
                m.chapter5_opened = true;
                if (std::find(m.unlocks.begin(), m.unlocks.end(), "rigs") == m.unlocks.end()) m.unlocks.push_back("rigs");
            }
            bool special = false;
            if (!sj && special_due(m, U(g))) {
                sj = pick_special(jobs, m, cars, U(g));
                special = sj != nullptr;
            }
            float cost = 0, fee = 0;
            int parts = 0, bolts = 0;
            if (sj) {
                auto dit = defs.find(sj->car_id);
                if (sj->id < kChapter2First && dit != defs.end()) {
                    for (const auto& q : sj->start) {
                        if (q.type != 0) { parts += 5; bolts += 20; continue; }
                        const PartDef* d = dit->second.part(q.subject);
                        if (!d) continue;
                        ++parts;
                        bolts += int(d->bolts.size());
                        cost += q.condition < 0 ? d->cost_max : repair_cost(*d, q.condition, 0);
                    }
                } else {
                    for (const auto& q : sj->start) { parts += q.type == 0 ? 1 : 8; bolts += q.type == 0 ? 4 : 30; }
                    for (const auto& q : sj->complete) { parts += q.type == 0 ? 1 : 0; bolts += q.type == 0 ? 4 : 0; }
                    cost = sj->fee / 2.2f;
                }
                fee = story_fee(*sj, true);
                m.set_job_done(sj->id);
                count_job(m, false, U(g), special);
                ++c.story_jobs;
                idle_story = 0;
                since_story = 0;
            } else {
                std::vector<const CarInfo*> pool = random_job_pool(cars, m.skill, true, december);
                pool.erase(std::remove_if(pool.begin(), pool.end(), [&](const CarInfo* ci) {
                               return !vehicle_open(*ci, m) || !defs.count(ci->id); }), pool.end());
                const CarInfo* ci = pick_vehicle(pool, U(g), U(g));
                if (!ci) { c.problems.push_back("no vehicle for a random job at skill " + std::to_string(m.skill)); break; }
                JobTuning t{m.skill, true, true, true};
                auto j = make_random_job(book, defs[ci->id], rnd, t);
                if (!j) continue;
                for (const auto& q : j->start) {
                    const PartDef* d = defs[ci->id].part(q.subject);
                    if (!d) continue;
                    ++parts;
                    bolts += int(d->bolts.size());
                    cost += q.condition < 0 ? d->cost_max : repair_cost(*d, q.condition, 0);
                }
                fee = j->fee;
                count_job(m, true, U(g));
                ++c.random_jobs;
                ++since_story;
                ++idle_story;
            }
            if (parts == 0) parts = 1;
            // --- do the work: money and time
            m.cash -= cost;
            bills::on_fee(m, fee);
            m.cash += fee;
            ++c.jobs;
            const int secs = parts * 10 + (bolts * 3) / 2;  // about 16 s a part: the original story (217 parts) is about an hour
            if (with_crew && !crew::crew(m).empty()) {
                for (int s = 0; s < secs; ++s) {  // the hires work alongside, second by second
                    ++m.work_time;
                    crew_second(m);
                    if (s % 60 == 0) cal::tick(m, 12);
                }
                cal::tick(m, 12);
            } else
            for (int s = 0; s < secs; s += cal::kDaySeconds / 2) {  // days pass while working
                m.work_time += std::min(cal::kDaySeconds / 2, secs - s);
                cal::tick(m, 12);
            }
            bills::settle(m);
            check_skill_enhanced(m, jobs);
            // --- grow the shop like a careful player
            if (m.chapter2_opened && bays::count(m, true) < bays::kMaxBays) {
                const int price = bays::build_price(m.bays);
                if (m.cash >= 3.0f * float(price) && m.skill >= bays::build_rank(m.bays) && bays::build(m)) ++c.bays_built;
            }
            if (!plans::heavy_bay(m) && m.cash >= 2.0f * 40000.0f && plans::can_buy(m, "heavy_bay") == plans::Can::yes && plans::buy(m, "heavy_bay"))
                mark("Heavy bay");
            c.low_cash = std::min(c.low_cash, double(m.cash));
            c.peak_cash = std::max(c.peak_cash, double(m.cash));
            const int h5 = int(hours(m));
            if (!c.cash_at_hour.count(h5)) c.cash_at_hour[h5] = m.cash;
            // --- milestones
            static const char* kLevels[] = {"", "Novice", "Handy", "Expert", "Mekada"};
            for (int l = 1; l <= m.skill && l <= 4; ++l) mark(kLevels[l]);
            if (story_left(m, 1) == 0) mark("Chapter 1 done");
            if (m.chapter2_opened && story_left(m, 2) == 0) mark("Chapter 2 done");
            if (m.chapter3_opened && story_left(m, 3) == 0) mark("Chapter 3 done");
            if (m.chapter4_opened && story_left(m, 4) == 0) mark("Chapter 4 done");
            if (m.chapter5_opened && story_left(m, 5) == 0) mark("Chapter 5 done");
            if (m.bays >= 2) mark("Second bay");
            if (m.bays >= 4) mark("Four bays");
            bool story_all = true;
            for (int ch = 1; ch <= 5; ++ch) story_all &= story_left(m, ch) == 0;
            if (story_all && m.skill >= 4) { mark("Everything"); break; }
            // --- dead ends: the story waits on something that never comes
            if (idle_story >= 400) {
                char b[200];
                std::snprintf(b, sizeof b, "story stalled: 400 random jobs without a story job (skill %d, gate act %d, next %d, cash $%.0f)",
                              m.skill, gate_act, story_next(jobs, m, cars, true, december) ? story_next(jobs, m, cars, true, december)->id : -1,
                              double(m.cash));
                c.problems.push_back(b);
                break;
            }
        }
        if (!marked["Everything"] && c.problems.empty() && !c.game_over)
            c.problems.push_back("ran out of steps (" + std::to_string(kMaxJobs) + " jobs) before finishing everything");
        if (c.game_over && !owner) c.problems.push_back("game over in Standard mode");
        if (!c.problems.empty()) ++stalled;
        all.push_back(std::move(c));
    }

    // --- report: each milestone's median hours, jobs and cash; problems; money over time
    std::vector<std::string> order = {"Novice", "Handy", "Second bay", "Expert", "Chapter 1 done", "Chapter 2 done", "Mekada",
                                      "Chapter 3 done", "Chapter 4 done", "Heavy bay", "Chapter 5 done", "Four bays", "Everything"};
    auto median = [](std::vector<double> v) {
        if (v.empty()) return -1.0;
        std::sort(v.begin(), v.end());
        return v[v.size() / 2];
    };
    std::printf("\n%-16s %8s %8s %8s %10s\n", "milestone", "reached", "hours", "jobs", "cash");
    for (const auto& name : order) {
        std::vector<double> h, j, cash;
        for (const auto& c : all)
            for (const auto& mk : c.marks)
                if (name == mk.what) { h.push_back(mk.hours); j.push_back(mk.jobs); cash.push_back(mk.cash); }
        std::printf("%-16s %5zu/%-2d %8.1f %8.0f %10.0f\n", name.c_str(), h.size(), careers, median(h), median(j), median(cash));
    }
    std::vector<double> lows, peaks, lates, cuts, seizes, fresh, lasts, bays, rnd, st;
    int overs = 0;
    for (const auto& c : all) {
        lows.push_back(c.low_cash); peaks.push_back(c.peak_cash); lates.push_back(c.late_notices); cuts.push_back(c.power_cuts);
        seizes.push_back(c.seized); fresh.push_back(c.fresh_starts); lasts.push_back(c.last_chances); bays.push_back(c.bays_built);
        rnd.push_back(c.random_jobs); st.push_back(c.story_jobs); overs += c.game_over;
    }
    std::printf("\nmedian per career: %.0f story jobs, %.0f random jobs, low cash $%.0f, peak cash $%.0f\n", median(st), median(rnd),
                median(lows), median(peaks));
    std::printf("trouble (median): %.0f late notices, %.0f power cuts, %.0f cars seized, %.0f fresh starts, %.0f last chances; "
                "game over in %d of %d\n", median(lates), median(cuts), median(seizes), median(fresh), median(lasts), overs, careers);
    std::printf("bays built (median): %.0f\n", median(bays));
    {
        std::vector<double> h, l, cj, cp, cy, cparts;
        for (const auto& c : all) { h.push_back(c.hires); l.push_back(c.crew_left); cj.push_back(c.crew_jobs); cp.push_back(c.crew_paid); cy.push_back(c.crew_yours); cparts.push_back(c.crew_parts); }
        std::printf("crew (median): %.0f hired, %.0f left, %.0f crew jobs, $%.0f paid to crew, $%.0f fees kept, $%.0f crew parts\n",
                    median(h), median(l), median(cj), median(cp), median(cy), median(cparts));
    }
    std::printf("\ncash by hours played (median):\n");
    for (int h = 0; h <= 60; ++h) {
        std::vector<double> v;
        for (const auto& c : all) if (auto it = c.cash_at_hour.find(h); it != c.cash_at_hour.end()) v.push_back(it->second);
        if (!v.empty()) std::printf("  %3d h  $%10.0f  (%zu careers)\n", h, median(v), v.size());
    }
    std::set<std::string> seen;
    for (const auto& c : all)
        for (const auto& p : c.problems)
            if (seen.insert(p.substr(0, 60)).second) std::printf("PROBLEM: %s\n", p.c_str());
    std::printf("\n%d of %d careers stalled\n", stalled, careers);
    return stalled ? 1 : 0;
}
