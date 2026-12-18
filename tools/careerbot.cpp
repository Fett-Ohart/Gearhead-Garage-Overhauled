// Career bot (gap check P1, economy B1): plays whole Enhanced careers without a screen (src/careersim.h) and reports
// where a career stalls and how money and rank move over time.
// Usage: gh_careerbot <asset pack> [careers=20] [owner=0] [december=0] [crew=1] [profile=typical|careful|sloppy] [shops=0]
// Exit code 1 when any career stalls (a dead end), so it can run after every merge.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "assets.h"
#include "careersim.h"
#include "economy.h"
#include "locations.h"
#include "mechanic.h"
#include "career.h"
#include "rarefinds.h"
#include "rarehires.h"

using namespace gh;
using sim::Career;
using sim::Ledger;

// --shop <manager skill> <honesty> <own week $> <weeks> [owner] [share 0-2]: one extra shop alone, averaged over 400
// tries, week by week (economy audit, Dec 17).
static int shop_mode(int argc, char** argv) {
    const float skill = argc > 2 ? float(std::atof(argv[2])) : 0.6f, honesty = argc > 3 ? float(std::atof(argv[3])) : 0.8f;
    const float own = argc > 4 ? float(std::atof(argv[4])) : 6000.0f;
    const int weeks = argc > 5 ? std::atoi(argv[5]) : 26;
    const bool owner = argc > 6 && std::atoi(argv[6]);
    const int share = argc > 7 ? std::atoi(argv[7]) : 1;
    const int tries = 400;
    const size_t nw = size_t(weeks);
    std::vector<double> take(nw), bills(nw), crew(nw), mgr(nw), net(nw), yours(nw), rating(nw);
    double total = 0, resale = 0, under = 0;
    std::srand(7);
    auto rnd = [] { return float(std::rand()) / float(RAND_MAX); };
    for (int t = 0; t < tries; ++t) {
        Mechanic m;
        m.name = "Shop" + std::to_string(t);
        m.skill = 3;
        m.owner = owner;
        m.cash = 1e6f;
        if (!locs::open_next(m, 1, true, true)) { std::puts("can't open"); return 2; }
        locs::set_share(m, 0, share);
        for (int k = 0; k < 20 && locs::ads(m).empty(); ++k) locs::weekly_ads(m, 1, rnd, {{"f1", "Pat"}, {"f2", "Lee"}, {"f3", "Sam"}});
        if (locs::ads(m).empty()) { std::puts("no ads"); return 2; }
        auto& a = m.crew["mgr_ads"][0]["who"];
        a["skill"] = skill;
        a["honesty"] = honesty;
        const auto ad = locs::ads(m)[0];
        if (!locs::hire(m, ad.who.id, 0, 1)) { std::puts("can't hire"); return 2; }
        if (Staff* s = locs::manager(m, 0)) { s->base_pay = float(locs::fair_base(skill)); s->skill = skill; s->honesty = honesty; }
        double sum = 0;
        for (int w = 0; w < weeks; ++w) {
            const int day = 8 + 7 * w;
            if (locs::question(m, 0)) {  // the wise answer
                const auto all = locs::shops(m);
                const auto* q = locs::question(m, 0);
                const std::string pre = all[0].site.id + ":";
                int pick = m.crew["locs"][all[0].site.id].value("wise_" + q->id.substr(pre.size()), 0);
                locs::answer(m, 0, pick, day);
            }
            const auto wk = locs::weekly(m, day, own, owner, rnd);
            if (locs::shops(m).empty() || !locs::manager(m, 0)) { under += 1.0 / tries; break; }
            const auto& rep = m.crew["locs"][locs::shops(m)[0].site.id]["reports"][0];
            take[size_t(w)] += rep.value("takings", 0) / double(tries);
            bills[size_t(w)] += rep.value("bills", 0) / double(tries);
            crew[size_t(w)] += rep.value("crew", 0) / double(tries);
            mgr[size_t(w)] += rep.value("manager", 0) / double(tries);
            net[size_t(w)] += rep.value("net", 0) / double(tries);
            yours[size_t(w)] += rep.value("yours", 0) / double(tries);
            rating[size_t(w)] += rep.value("rating", 0.0) / double(tries);
            sum += wk.cash_in - wk.cash_out;
        }
        total += sum / tries;
        if (locs::count(m) > 0) resale += locs::sell_value(m, 0) / double(tries);
    }
    std::printf("one shop: manager skill %.2f honesty %.2f, your own week $%.0f, %s, share level %d, %d tries\n", skill, honesty, own, owner ? "Owner" : "Standard", share, tries);
    std::printf("week  takings   rent   crew  manager    net  yours  rating\n");
    for (int w = 0; w < weeks; ++w)
        std::printf("%4d %8.0f %6.0f %6.0f %8.0f %6.0f %6.0f   %.2f\n", w + 1, take[size_t(w)], bills[size_t(w)], crew[size_t(w)], mgr[size_t(w)], net[size_t(w)], yours[size_t(w)], rating[size_t(w)]);
    std::printf("total to you over %d weeks: $%.0f (down payment $%d, resale now $%.0f); gone under/lost manager: %.0f%%\n", weeks, total, locs::tuning().down[0], resale, under * 100);
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--shop") return shop_mode(argc, argv);
    if (argc < 2) { std::puts("usage: gh_careerbot <asset pack> [careers] [owner] [december] [crew] [profile]"); return 2; }
    AssetPack pack;
    if (!pack.open(argv[1])) { std::printf("can't open %s\n", argv[1]); return 2; }
    const int careers = argc > 2 ? std::max(1, std::atoi(argv[2])) : 20;
    sim::Options o;
    o.owner = argc > 3 && std::atoi(argv[3]);
    o.december = argc > 4 && std::atoi(argv[4]);
    o.crew = !(argc > 5 && std::atoi(argv[5]) == 0);  // 5th arg 0: no hired crew
    o.who = sim::profile(argc > 6 ? argv[6] : "typical");
    o.shops = argc > 7 && std::atoi(argv[7]);  // Phase 6: extra shops
    // 8th arg 1: every side system an active player uses (hauling, car shows, service jobs, trades, shops run well)
    if (argc > 8 && std::atoi(argv[8])) o.haul = o.shows = o.service = o.trades = o.smart_shops = o.rare = true;
    o.after_hours = argc > 9 ? float(std::atof(argv[9])) : 0.0f;  // 9th arg: hours of play after the story is all done
    // Tuning sweeps: GH_ECON="rate=9000,9800,10600,11400,12150;supplies=0.04;rent=..;power=..;fee=25000;secs=10,1.5"
    if (const char* e = std::getenv("GH_ECON")) {
        econ::Tuning& t = econ::tuning();
        std::string s = e;
        size_t at = 0;
        while (at < s.size()) {
            size_t end = s.find(';', at);
            if (end == std::string::npos) end = s.size();
            const std::string kv = s.substr(at, end - at);
            at = end + 1;
            const size_t eq = kv.find('=');
            if (eq == std::string::npos) continue;
            const std::string k = kv.substr(0, eq);
            std::vector<float> v;
            for (size_t p = eq + 1; p < kv.size();) {
                size_t c = kv.find(',', p);
                if (c == std::string::npos) c = kv.size();
                v.push_back(std::strtof(kv.substr(p, c - p).c_str(), nullptr));
                p = c + 1;
            }
            auto five = [&](auto* dst) { for (size_t i = 0; i < 5 && i < v.size(); ++i) dst[i] = decltype(+dst[0])(v[i]); };
            if (k == "rate") five(t.rate);
            if (k == "rent") five(t.rent);
            if (k == "power") five(t.power);
            if (k == "supplies" && !v.empty()) t.supplies = v[0];
            if (k == "secs" && v.size() >= 2) { t.part_secs = v[0]; t.bolt_secs = v[1]; }
            if (k == "fee" && !v.empty()) t.mekada_fee = v[0];
            if (k == "hold" && v.size() >= 2) { t.hold_handy = v[0]; t.hold_expert = v[1]; }
            if (k == "bays" && v.size() >= 3) for (int i = 0; i < 3; ++i) t.bay_price[i] = int(v[size_t(i)]);
            if (k == "owner" && v.size() >= 2) { t.owner_pay = v[0]; t.owner_bills = v[1]; }
        }
    }
    sim::World w;
    std::string err;
    if (!w.load(pack, err)) { std::printf("story: %s\n", err.c_str()); return 2; }
    std::printf("career bot: %d %s careers, %s player, %zu story jobs, %zu vehicles%s%s\n", careers, o.owner ? "Owner" : "Standard",
                o.who.name.c_str(), w.jobs.size(), w.cars.size(), o.december ? ", in December" : "", o.crew ? "" : ", no crew");
    std::vector<Career> all;
    int stalled = 0;
    Ledger total[5][2];
    const int first = std::getenv("GH_BOT_FIRST") ? std::max(0, std::atoi(std::getenv("GH_BOT_FIRST"))) : 0;  // split a big run over processes
    for (int run = 0; run < careers; ++run) {
        Career c = sim::run(w, o, unsigned((first + run) * 7919 + 17));
        for (int l = 0; l < 5; ++l)
            for (int k = 0; k < 2; ++k) {
                const Ledger& a = c.ledger[l][k];
                Ledger& t = total[l][k];
                t.jobs += a.jobs; t.fee += a.fee; t.parts += a.parts; t.bills += a.bills; t.bays += a.bays;
                t.nparts += a.nparts; t.bolts += a.bolts; t.secs += a.secs;
            }
        if (!c.problems.empty()) ++stalled;
        all.push_back(std::move(c));
    }

    {
        std::printf("\nledger (all careers, averages per job): level kind jobs fee parts margin%% bills bays nparts bolts mins\n");
        static const char* lv[] = {"Rookie", "Novice", "Handy", "Expert", "Mekada"};
        for (int l = 0; l < 5; ++l)
            for (int k = 0; k < 2; ++k) {
                const Ledger& L = total[l][k];
                if (L.jobs == 0) continue;
                std::printf("%-7s %-6s %7.0f %8.0f %8.0f %6.0f%% %7.0f %7.0f\n", lv[l], k ? "story" : "random", L.jobs / careers,
                            L.fee / L.jobs, L.parts / L.jobs, L.fee > 0 ? 100.0 * (L.fee - L.parts) / L.fee : 0.0, L.bills / L.jobs,
                            L.bays / L.jobs);
                std::printf("        %5.1f parts %6.1f bolts %5.1f min\n", L.nparts / L.jobs, L.bolts / L.jobs, L.secs / L.jobs / 60);
            }
    }
    // --- report: each milestone's median hours, jobs and cash; problems; money over time
    std::vector<std::string> order = {"Novice", "Handy", "Second bay", "Expert", "Chapter 1 done", "Chapter 2 done", "Mekada",
                                      "Chapter 3 done", "Chapter 4 done", "Chapter 5 done", "Four bays", "Everything"};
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
    {
        int closed = 0;
        for (const auto& c : all) closed += c.fresh_starts > 0 || c.game_over;
        std::printf("closed down at least once (or game over) in %d of %d\n", closed, careers);
    }
    std::printf("bays built (median): %.0f\n", median(bays));
    {
        std::vector<double> h, l, cj, cp, cy, cparts;
        for (const auto& c : all) { h.push_back(c.hires); l.push_back(c.crew_left); cj.push_back(c.crew_jobs); cp.push_back(c.crew_paid); cy.push_back(c.crew_yours); cparts.push_back(c.crew_parts); }
        std::printf("crew (median): %.0f hired, %.0f left, %.0f crew jobs, $%.0f paid to crew, $%.0f fees kept, $%.0f crew parts\n",
                    median(h), median(l), median(cj), median(cp), median(cy), median(cparts));
        std::vector<double> sup, waste, fl, fp, hrs, cb, cbc;
        for (const auto& c : all) { sup.push_back(c.supplies); waste.push_back(c.wasted); fl.push_back(c.flips); fp.push_back(c.flip_profit); hrs.push_back(c.hours); cb.push_back(c.comebacks); cbc.push_back(c.comeback_cost); }
        std::printf("money (median): $%.0f supplies, $%.0f wasted on wrong parts, %.0f flips making $%.0f, %.0f comebacks costing $%.0f; career %.1f hours\n",
                    median(sup), median(waste), median(fl), median(fp), median(cb), median(cbc), median(hrs));
    }
    if (o.shops) {
        std::vector<double> so, si, sx, mh, mf;
        for (const auto& c : all) { so.push_back(c.shops_opened); si.push_back(c.shop_in); sx.push_back(c.shop_out); mh.push_back(c.managers_hired); mf.push_back(c.managers_fired); }
        std::printf("extra shops (median): %.0f opened, $%.0f in, $%.0f lost, %.0f managers hired, %.0f fired\n", median(so), median(si), median(sx), median(mh), median(mf));
    }
    {  // economy audit: average per career, by system
        std::map<std::string, double> net, mins;
        std::map<std::string, double> cnt;
        double hrs = 0, resale = 0;
        for (const auto& c : all) {
            for (const auto& [k, v] : c.net) net[k] += v / careers;
            for (const auto& [k, v] : c.mins) mins[k] += v / careers;
            for (const auto& [k, v] : c.count) cnt[k] += double(v) / careers;
            hrs += c.hours / careers;
            resale += c.shop_resale / careers;
        }
        double total = 0;
        std::printf("\nmoney by system (average per career, %.1f h):\n", hrs);
        for (const auto& [k, v] : net) { std::printf("  %-44s %10.0f\n", k.c_str(), v); total += v; }
        std::printf("  %-44s %10.0f  (+ shops' resale value $%.0f)\n", "total", total, resale);
        std::printf("player bench minutes by system:\n");
        for (const auto& [k, v] : mins) std::printf("  %-44s %8.0f min\n", k.c_str(), v);
        std::printf("counts:\n");
        for (const auto& [k, v] : cnt) std::printf("  %-44s %8.1f\n", k.c_str(), v);
    }
    if (o.rare || std::getenv("GH_COVERAGE")) {  // content coverage: what never came up in any career
        std::map<int, int> done, veh;
        std::map<std::string, int> met, seen;
        for (const auto& c : all) {
            std::set<int> once(c.jobs_done.begin(), c.jobs_done.end());
            for (int id : once) ++done[id];
            for (const auto& [id, n] : c.vehicles) veh[id] += n;
            for (const auto& k : std::set<std::string>(c.rare_met.begin(), c.rare_met.end())) ++met[k];
            for (const auto& k : std::set<std::string>(c.finds_seen.begin(), c.finds_seen.end())) ++seen[k];
        }
        std::printf("\ncontent never seen in %d careers:\n", careers);
        int miss = 0;
        for (const auto& j : w.jobs) {
            if (!o.december && (is_december_job(j.id) || holiday_job(j.id))) continue;
            if (!done.count(j.id)) { std::printf("  story/special job %d (%s, car %d)\n", j.id, j.special ? "special" : "story", j.car_id); ++miss; }
        }
        std::map<std::string, std::pair<int, int>> by_kind;  // kind -> seen, total
        for (const auto& ci : w.cars) {
            auto& bk = by_kind[kind_key(ci)];
            ++bk.second;
            if (veh.count(ci.id)) ++bk.first;
            else if (kind_key(ci) != "semi_trailer") std::printf("  vehicle never a customer job: %d %s (%s%s%s)\n", ci.id, ci.folder.c_str(), kind_key(ci).c_str(),
                                                               ci.unlock.empty() ? "" : ", unlock ", ci.unlock.c_str());
        }
        for (const auto& [k, v] : by_kind) std::printf("  vehicles of type %-14s %3d of %3d seen as jobs\n", k.c_str(), v.first, v.second);
        for (const auto& k : rarehires::kinds()) std::printf("  rare hire %-10s met in %d of %d careers\n", k.id, met[k.id], careers);
        for (const auto& f : rarefinds::finds()) if (!seen[f.id]) std::printf("  rare find never came up: %s (%s, when %s)\n", f.id, f.folder, f.when);
        int fs = 0;
        for (const auto& f : rarefinds::finds()) fs += seen[f.id] > 0;
        std::printf("  rare finds seen: %d of %zu; story/special jobs never done: %d\n", fs, rarefinds::finds().size(), miss);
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
