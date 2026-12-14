// Career pacing (part 10.0): how much work (parts handled) each skill level and the end of the story take, original
// vs Enhanced, averaged over 40 careers. The player only takes jobs (no car flips). Argument 1 adds Chapter 2.
// Argument 3 = 1 switches the Enhanced parts kit on (parts/cars/<car>/parts.json) for both runs and first lists each
// car's stock parts and bolts with and without it against the official cars' range. Argument 4 = 1 adds the Enhanced
// job extras to random jobs (their pay, the parts they need, and the work: a part fitted or taken off counts 1, a paint
// job 3); decal extras are left out (no catalog here).
#include <cstdio>
#include <cstdlib>
#include <random>
#include <map>
#include <algorithm>
#include "assets.h"
#include "cardef.h"
#include "jobgen.h"
#include "jobs.h"
#include "career.h"
#include "autocar.h"
#include "upgrades.h"
using namespace gh;
struct Res { double work_level[5]{}; double jobs_level[5]{}; double work_story=0, jobs_story=0, cash_story=0, random_story=0; };
int main(int argc, char** argv) {
    AssetPack pack; pack.open(argv[1]);
    bool ch2 = argc > 2 && std::atoi(argv[2]);
    bool kit = argc > 3 && std::atoi(argv[3]);
    bool extras = argc > 4 && std::atoi(argv[4]);
    double extra_jobs = 0, extra_pay = 0, extra_cost = 0, extra_work = 0, random_jobs = 0, random_fee = 0, random_work = 0;
    CommentBook book; load_comments(pack, book);
    auto cars = list_cars(pack);
    if (std::getenv("GH_NO_BIKES"))  // the pace without motorcycles, to compare
        cars.erase(std::remove_if(cars.begin(), cars.end(), [](const CarInfo& c) { return c.kind == VehicleKind::bike; }), cars.end());
    if (std::getenv("GH_NO_NEW_CARS"))  // the pace without the 2002-2010 cars, to compare
        cars.erase(std::remove_if(cars.begin(), cars.end(), [](const CarInfo& c) { return !c.set.empty(); }), cars.end());
    if (kit) {
        int lo_p = 1 << 30, hi_p = 0, lo_b = 1 << 30, hi_b = 0;
        auto count = [](const CarDef& d, int& parts, int& bolts) {
            parts = bolts = 0;
            for (auto& p : d.parts) if (!p.custom) { ++parts; bolts += int(p.bolts.size()); }
        };
        for (auto& c : cars) {
            CarDef d; std::string e; int p = 0, b = 0;
            if (!original_vehicle(c) || !load_cardef(pack, c.folder, d, e, false)) continue;
            count(d, p, b);
            if (b == 0) continue;  // Santa's sleigh
            lo_p = std::min(lo_p, p); hi_p = std::max(hi_p, p); lo_b = std::min(lo_b, b); hi_b = std::max(hi_b, b);
        }
        std::printf("official stock cars: %d-%d parts, %d-%d bolts\n", lo_p, hi_p, lo_b, hi_b);
        for (auto& c : cars) {
            CarDef d; std::string e; int p0 = 0, b0 = 0, p1 = 0, b1 = 0, up = 0, upb = 0;
            if (!c.set.empty() || !load_cardef(pack, c.folder, d, e, false)) continue;  // the official kits
            count(d, p0, b0);
            if (!apply_parts_kit(pack, c.folder, d)) continue;
            count(d, p1, b1);
            for (auto& q : d.parts) if (q.kit && q.custom) { ++up; upb += int(q.bolts.size()); }
            std::printf("  %-10s stock %d -> %d parts, %d -> %d bolts%s; %d kit upgrades (%d bolts)\n", c.folder.c_str(), p0, p1, b0, b1,
                        (p1 > hi_p || b1 > hi_b) ? "  OVER the official range" : "", up, upb);
        }
        set_parts_kit(true);
    }
    std::map<int, CarDef> defs;
    for (auto& c : cars) { CarDef d; std::string e; if (load_cardef(pack, c.folder, d, e)) defs[c.id] = std::move(d); }
    auto jobs = load_jobs(pack);
    if (ch2) {  // the real Chapter 2 (story/chapter2.json); December jobs left out
        std::string err;
        std::vector<Job> story;
        if (!load_story(pack, cars, story, err)) { std::printf("chapter 2: %s\n", err.c_str()); return 1; }
        for (auto& j : story) if (!is_december_job(j.id) && !holiday_job(j.id)) jobs.push_back(j);  // (special customers counted as story jobs, as before)
        // story order: a job placed "after" another comes right after it (career.h story_slot)
        std::stable_sort(jobs.begin(), jobs.end(), [](const Job& a, const Job& b) {
            if (story_slot(a) != story_slot(b)) return story_slot(a) < story_slot(b);
            return (a.after >= 0) != (b.after >= 0) ? a.after < 0 : a.id < b.id;
        });
        std::printf("story jobs: %zu\n", jobs.size());
    }
    {  // Bikes vs cars (Enhanced random jobs at each skill): parts, bolts, fee and fee per bolt (a bolt ~ the work)
        bool any_bike = false;
        for (auto& c : cars) any_bike |= c.kind == VehicleKind::bike;
        if (any_bike) {
            std::printf("random jobs, cars vs bikes (Enhanced, 300 each per skill):\n");
            for (int skill = 1; skill < 5; ++skill)
                for (int kind = 0; kind < 2; ++kind) {
                    std::mt19937 g(skill * 101 + kind); std::uniform_real_distribution<float> U(0, 1); JobRandom rnd = [&] { return U(g); };
                    double parts = 0, bolts = 0, fee = 0; int n = 0;
                    std::vector<const CarInfo*> pool;
                    for (auto& c : cars)
                        if (c.min_skill <= skill && c.id != kSantaCarId && int(c.kind == VehicleKind::bike) == kind) pool.push_back(&c);
                    if (pool.empty()) continue;
                    for (int i = 0; i < 300; ++i) {
                        const CarInfo* ci = pool[size_t(U(g) * pool.size()) % pool.size()];
                        auto j = make_random_job(book, defs[ci->id], rnd, {skill, true, true, true});
                        if (!j) continue;
                        for (auto& q : j->start) {
                            const PartDef* d = defs[ci->id].part(q.subject); if (!d) continue;
                            parts += 1; bolts += double(d->bolts.size());
                        }
                        fee += j->fee; ++n;
                    }
                    if (n) std::printf("  skill %d %s: %.1f parts, %.1f bolts, fee $%.0f, $%.1f per bolt\n", skill, kind ? "bikes" : "cars ",
                                       parts / n, bolts / n, fee / n, bolts > 0 ? fee / bolts : 0.0);
                }
        }
    }
    for (int mode = 0; mode < 2; ++mode) {
        const bool enh = mode == 1;
        Res avg; const int runs = 40;
        for (int run = 0; run < runs; ++run) {
            std::mt19937 g(run * 31 + 7); std::uniform_real_distribution<float> U(0, 1); JobRandom rnd = [&] { return U(g); };
            Mechanic m; double work = 0; int njobs = 0; Res r; bool story_over = false;
            for (int l = 0; l < 5; ++l) r.work_level[l] = -1;
            r.work_level[0] = 0;
            for (int step = 0; step < 3000 && m.skill < 4 + 1; ++step) {
                // next story job, honoring act skill gates (Enhanced) and gaps
                const Job* sj = nullptr;
                for (auto& j : jobs) {
                    if (m.job_done(j.id)) continue;
                    if (j.id >= kChapter2First) { if (!enh) continue; int a = 0; for (; a < 5; ++a) if (story_slot(j) <= kActs[a].last) break; if (a < 5 && m.skill < kActs[a].min_skill) continue; }
                    sj = &j; break;
                }
                bool all = true; for (auto& j : jobs) if (!m.job_done(j.id) && (enh || j.id < kChapter2First)) all = false;
                if (all && !story_over) { story_over = true; r.work_story = work; r.jobs_story = njobs; r.cash_story = m.cash; r.random_story = m.random_done; }
                if (sj && enh && !story_ready(m, *sj)) sj = nullptr;
                if (story_over && m.skill >= 4) break;
                if (sj) {
                    float cost = 0; int parts = 0;
                    auto dit = defs.find(sj->car_id);
                    if (sj->id < kChapter2First && dit != defs.end()) {
                        for (auto& q : sj->start) { if (q.type == 0) { const PartDef* d = dit->second.part(q.subject); if (!d) continue; ++parts; cost += q.condition < 0 ? d->cost_max : repair_cost(*d, q.condition, 0); } else parts += 5; }
                    } else {  // Chapter 2: parts to fix or fit; the fees are set at about twice the parts
                        for (auto& q : sj->start) parts += q.type == 0 ? 1 : 8;
                        for (auto& q : sj->complete) parts += q.type == 0 ? 1 : 0;
                        cost = sj->fee / 2.2f;
                    }
                    if (parts == 0) parts = 1;
                    m.cash += story_fee(*sj, enh) - cost; work += parts; ++njobs;
                    m.set_job_done(sj->id); count_job(m, false, U(g));
                } else {
                    std::vector<const CarInfo*> pool;
                    for (auto& c : cars)
                        if (c.min_skill <= m.skill && c.id != kSantaCarId && (enh || original_vehicle(c))) pool.push_back(&c);
                    const CarInfo* ci = enh ? pick_vehicle(pool, U(g), U(g)) : pool[size_t(U(g) * pool.size()) % pool.size()];
                    JobTuning t; if (enh) t = {m.skill, true, true, true};
                    auto j = make_random_job(book, defs[ci->id], rnd, t);
                    if (!j) continue;
                    float cost = 0; int parts = 0;
                    for (auto& q : j->start) { const PartDef* d = defs[ci->id].part(q.subject); if (!d) continue; ++parts; cost += q.condition < 0 ? d->cost_max : repair_cost(*d, q.condition, 0); }
                    if (enh && extras) {
                        const float before_fee = j->fee;
                        add_extras(*j, defs[ci->id], {}, m.skill, rnd);
                        float xc = 0; int xw = 0;
                        for (auto& e : j->extras) {
                            const PartDef* d = defs[ci->id].part(e.a);
                            if ((e.kind == Job::Extra::upgrade && d) || e.kind == Job::Extra::wheels || e.kind == Job::Extra::perf) {
                                // the parts asked for, and the stock parts they replace taken off
                                std::vector<int> want = e.kind == Job::Extra::upgrade ? std::vector<int>{e.a} : e.parts;
                                for (int id : want) if (const PartDef* w = defs[ci->id].part(id)) { xc += w->cost_max; xw += 1; }
                                if (auto off = upgrade_route(defs[ci->id], want)) xw += int(off->size());
                            }
                            else if (e.kind == Job::Extra::remove) xw += 1;
                            else if (e.kind == Job::Extra::paint || e.kind == Job::Extra::rusty) xw += 3;
                            else if (e.kind == Job::Extra::deadline) j->fee += e.pay * 0.5f;  // made in time about half the time
                        }
                        if (!j->extras.empty()) { ++extra_jobs; extra_pay += j->fee - before_fee; extra_cost += xc; extra_work += xw; }
                        cost += xc; parts += xw;
                    }
                    if (enh) { ++random_jobs; random_fee += j->fee; random_work += parts; }
                    m.cash += j->fee - cost; work += parts; ++njobs; count_job(m, true, U(g));
                }
                int before = m.skill;
                if (enh)
                    if (const int test = rank_test_due(m, jobs); test >= 2) m.stats["rank_test_" + std::to_string(test)] = 1;  // R3 passed
                if (enh) check_skill_enhanced(m, jobs); else m.check_skill_advance();
                for (int l = before + 1; l <= m.skill; ++l) { r.work_level[l] = work; r.jobs_level[l] = njobs; }
            }
            for (int l = 0; l < 5; ++l) { avg.work_level[l] += r.work_level[l] / runs; avg.jobs_level[l] += r.jobs_level[l] / runs; }
            avg.work_story += r.work_story / runs; avg.jobs_story += r.jobs_story / runs; avg.cash_story += r.cash_story / runs; avg.random_story += r.random_story / runs;
        }
        if (enh && random_jobs > 0)
            std::printf("random jobs: average fee $%.0f, %.1f parts handled\n", random_fee / random_jobs, random_work / random_jobs);
        if (enh && extras && extra_jobs > 0)
            std::printf("job extras: on %.0f%% of random jobs, adding $%.0f pay, $%.0f parts, %.1f parts of work on average\n",
                        100.0 * extra_jobs / random_jobs, extra_pay / extra_jobs, extra_cost / extra_jobs, extra_work / extra_jobs);
        std::printf("%s: story done after %.0f jobs (%.0f random), work %.0f parts, cash $%.0f\n", enh ? "Enhanced" : "Original", avg.jobs_story, avg.random_story, avg.work_story, avg.cash_story);
        for (int l = 1; l < 5; ++l) std::printf("   level %d at job %.0f, work %.0f\n", l, avg.jobs_level[l], avg.work_level[l]);
    }
}
