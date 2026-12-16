// Career bot (gap check P1, economy B1): plays whole Enhanced careers without a screen (src/careersim.h) and reports
// where a career stalls and how money and rank move over time.
// Usage: gh_careerbot <asset pack> [careers=20] [owner=0] [december=0] [crew=1] [profile=typical|careful|sloppy] [shops=0]
// Exit code 1 when any career stalls (a dead end), so it can run after every merge.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

#include "assets.h"
#include "careersim.h"
#include "economy.h"

using namespace gh;
using sim::Career;
using sim::Ledger;

int main(int argc, char** argv) {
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
    for (int run = 0; run < careers; ++run) {
        Career c = sim::run(w, o, unsigned(run * 7919 + 17));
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
