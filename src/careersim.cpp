#include "careersim.h"

#include "locations.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <random>

#include "autocar.h"
#include "bills.h"
#include "calendar.h"
#include "career.h"
#include "crew.h"
#include "economy.h"
#include "mechanic.h"
#include "shopbays.h"
#include "shopplans.h"
#include "upgrades.h"
#include "carshow.h"
#include "haul.h"
#include "kinds.h"
#include "service.h"
#include "trades.h"
#include "rarefinds.h"
#include "rarehires.h"

namespace gh::sim {

Profile profile(const std::string& name) {
    Profile p;
    p.name = name;
    if (name == "careful") return p;
    if (name == "active") {  // economy audit: quick at the bench, flips often, grows the shop early, uses every system
        p.pace = 1.25f;
        p.buy_new = 0.15f;
        p.wrong_part = 0.05f;
        p.flip_every = 20;
        p.build_at = 1.5f;
        return p;
    }
    if (name == "sloppy") {
        p.pace = 2.2f;
        p.buy_new = 0.6f;
        p.wrong_part = 0.2f;
        p.flip_every = 25;
        p.build_at = 1.5f;
        return p;
    }
    p.name = "typical";
    p.pace = 1.6f;
    p.buy_new = 0.25f;
    p.wrong_part = 0.1f;
    p.flip_every = 40;
    p.build_at = 2.0f;
    return p;
}

bool World::load(AssetPack& pack, std::string& err) {
    set_parts_kit(true);
    load_kind_profiles(pack);  // as the game does (main.cpp): rigs, ATVs, tractors, RVs read as their own types
    load_comments(pack, book);
    cars = list_cars(pack);
    for (const auto& c : cars) {
        CarDef d;
        std::string e;
        if (load_cardef(pack, c.folder, d, e)) defs[c.id] = std::move(d);
    }
    jobs = load_jobs(pack);  // the original 31, then the story chapters, as the game loads them
    return load_story(pack, cars, jobs, err);
}

double Career::hours_at(const std::string& milestone) const {
    for (const auto& mk : marks)
        if (mk.what == milestone) return mk.hours;
    return -1;
}

namespace {
int chapter_of(int id) {
    if (id < kChapter2First) return 1;
    if (chapter3_job(id)) return 3;
    if (chapter4_job(id)) return 4;
    if (chapter5_job(id) || chapter5_special(id)) return 5;
    return 2;
}
double hours(const Mechanic& m) { return m.work_time / 3600.0; }
}  // namespace

Career run(const World& w, const Options& o, unsigned seed) {
    const auto& cars = w.cars;
    const auto& jobs = w.jobs;
    const Profile& who = o.who;
    std::mt19937 g(seed);
    std::uniform_real_distribution<float> U(0, 1);
    JobRandom rnd = [&] { return U(g); };
    auto def_of = [&](int id) -> const CarDef* {
        auto it = w.defs.find(id);
        return it == w.defs.end() ? nullptr : &it->second;
    };
    auto story_left = [&](const Mechanic& m, int chapter) {
        int n = 0;
        for (const auto& j : jobs)
            if (!j.special && !is_december_job(j.id) && !holiday_job(j.id) && chapter_of(j.id) == chapter && !m.job_done(j.id)) ++n;
        return n;
    };
    Career c;
    Mechanic m;
    m.name = "Bot";
    m.owner = o.owner;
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
        if (!o.crew || mm.bays < 2) return;
        crew::weekly_ads(mm, d, false, std::min(1.0f, float(c.jobs) / 60.0f), o.december, rnd);
        const auto ads = crew::ads(mm);
        for (size_t k = 0; k < ads.size(); ++k)
            if (ads[k].ask <= crew::fair_share(ads[k].who.rank) + 0.05f && crew::hire(mm, k, d)) { ++c.hires; break; }
        for (const auto& id : crew::weekly(mm, d, rnd)) { crew::leave(mm, id, "moved on", d); ++c.crew_left; }
        for (const auto& id : crew::retiring(mm, d)) { crew::leave(mm, id, "retired", d); ++c.crew_left; }
    });
    // Extra shops (Phase 6): opened once the cash is well over the down payment, a fair-asking manager hired, a
    // manager whose money goes missing let go, questions answered at random; a loss is a bill.
    double earned_at_week = 0;
    cal::on_new_week([&](Mechanic& mm, int d) {
        if (!o.shops) return;
        double earned = c.crew_yours;  // your own bays' week: fees plus the crew jobs' share
        for (const auto& lv : c.ledger) for (const auto& k : lv) earned += k.fee;
        const float own = float(earned - earned_at_week);
        earned_at_week = earned;
        const bool ch2 = story_left(mm, 2) == 0 && mm.chapter2_opened;
        const locs::Next n = locs::next(mm, true, ch2);
        if (n.index >= 0 && n.waiting.empty() && mm.cash >= 1.3f * float(n.price) && locs::open_next(mm, d, true, ch2)) {
            ++c.shops_opened;
            c.shop_down += n.price;
        }
        locs::weekly_ads(mm, d, rnd);
        for (int k = 0; k < locs::count(mm); ++k) {
            const Staff* mg = locs::manager(mm, k);
            if (mg && d - mg->hired_day > 35 && mg->honesty < 0.5f) { locs::fire(mm, k, d); ++c.managers_fired; mg = nullptr; }
            if (!mg && o.smart_shops) {  // the best reply that asks a fair wage (the ad lines hint at skill and honesty)
                const auto ads = locs::ads(mm);
                int best = -1;
                float score = -1;
                for (size_t a = 0; a < ads.size(); ++a)
                    if (float(ads[a].ask) <= float(locs::fair_base(ads[a].who.skill)) * 1.3f) {
                        const float sc = ads[a].who.skill * 0.6f + ads[a].who.honesty * 0.4f;
                        if (sc > score) { score = sc; best = int(a); }
                    }
                if (best >= 0 && locs::hire(mm, ads[size_t(best)].who.id, k, d)) ++c.managers_hired;
            } else if (!mg)
                for (const auto& a : locs::ads(mm))
                    if (float(a.ask) <= float(locs::fair_base(a.who.skill)) * 1.2f && locs::hire(mm, a.who.id, k, d)) { ++c.managers_hired; break; }
            if (const StaffDecision* q = locs::question(mm, k)) {
                int pick = int(U(g) * 2.0f);
                if (o.smart_shops && U(g) < 0.8f) {  // the sensible answer, most of the time
                    const auto all = locs::shops(mm);
                    const std::string pre = all[size_t(k)].site.id + ":";
                    if (q->id.rfind(pre, 0) == 0 && mm.crew.is_object() && mm.crew.contains("locs"))
                        pick = mm.crew["locs"][all[size_t(k)].site.id].value("wise_" + q->id.substr(pre.size()), pick);
                }
                locs::answer(mm, k, pick, d);
            }
        }
        const auto wk = locs::weekly(mm, d, own, mm.owner, rnd);
        c.shop_in += wk.cash_in;
        c.shop_out += wk.cash_out;
        if (wk.cash_out > 0) bills::charge(mm, d, wk.cash_out, "Shops");
    });
    // Hauling (G3, economy audit): once Chapter 5 opens and the Heavy Bay is in, an active player buys a semi for
    // each heavy bay, hires a fair driver for it and lets the drivers pick their loads (the shipper's trailer). A
    // rig comes back worn: the player fixes the worn parts at the bench (parts + bench time).
    std::vector<int> rigs;
    std::map<int, float> rig_cond;
    float rig_price = 0, rig_part = 0, rig_bolts = 6;
    {
        double sum = 0, parts = 0, bolts = 0;
        int n = 0;
        for (const auto& ci : cars)
            if (kind_key(ci) == "rig")
                if (const auto it = w.defs.find(ci.id); it != w.defs.end()) {
                    double v = 0;
                    for (const auto& p : it->second.parts) { v += p.cost_max; parts += p.cost_max; bolts += double(p.bolts.size()); }
                    sum += v;
                    n += int(it->second.parts.size()) > 0;
                    rig_part = float(it->second.parts.size());
                }
        if (n > 0) {
            rig_price = float(sum / n * 0.6);  // a used road-ready semi at the lot: about 60% of its parts new
            int np = 0;
            for (const auto& ci : cars) if (kind_key(ci) == "rig") if (const auto it = w.defs.find(ci.id); it != w.defs.end()) np += int(it->second.parts.size());
            rig_part = np > 0 ? float(parts / np) : 200.0f;
            rig_bolts = np > 0 ? float(bolts / np) : 6.0f;
        }
    }
    if (std::getenv("GH_DEBUG")) std::printf("rig price %.0f part %.0f bolts %.1f\n", rig_price, rig_part, rig_bolts);
    int pending_secs = 0;  // bench time owed to side work (rig repairs, show prep), spent with the next job
    if (o.haul) cal::on_new_day([&](Mechanic& mm, int d) {
        if (!haul::open(mm) || !plans::heavy_bay(mm)) return;
        const int slots = plans::haul_slots(mm);
        if (int(rigs.size()) < slots && rig_price > 0 && mm.cash >= 1.25f * rig_price) {
            mm.cash -= rig_price;
            c.rig_spent += rig_price;
            c.net["hauling: rigs bought"] -= rig_price;
            const int cn = 9000 + int(rigs.size());
            rigs.push_back(cn);
            rig_cond[cn] = 1.0f;
        }
        haul::daily_board(mm, d, o.december ? 12 : 6, rnd);
        int out = int(haul::trips(mm).size());
        for (int cn : rigs) {
            if (out >= haul::max_out(mm, slots)) { ++c.count["rig days: all slots out"]; break; }
            if (haul::on_road(mm, cn)) { ++c.count["rig days: on the road"]; continue; }
            const std::string drv = haul::driver_of(mm, cn);
            if (drv.empty()) { ++c.count["rig days: no driver"]; continue; }
            if (rig_cond[cn] < 0.6f) {  // the player fixes it first: the worn parts at catalog price, bench time
                const float lost = 1.0f - rig_cond[cn];
                const int n = std::max(1, int(std::lround(lost * 10.0f)));
                const float cost = float(n) * rig_part * 0.35f;
                mm.cash -= cost;
                c.net["hauling: rig repairs"] -= cost;
                const int secs = int(float(n) * (econ::tuning().part_secs + econ::tuning().bolt_secs * rig_bolts) * who.pace);
                pending_secs += secs;
                c.mins["hauling: rig repairs"] += secs / 60.0;
                rig_cond[cn] = 1.0f;
            }
            const auto b = haul::board(mm);
            const int i = haul::best_load(b, "any", false);
            if (i >= 0 && haul::start(mm, drv, cn, 0, b[size_t(i)].id, d)) { ++out; ++c.count["loads"]; }
            else ++c.count[i < 0 ? "rig days: no load on the board" : "rig days: start refused"];
        }
        const auto evs = haul::day(mm, d, rnd, [&](int cn) { return rig_cond.count(cn) ? rig_cond[cn] : 1.0f; }, [](int) { return true; });
        for (const auto& e : evs) {
            mm.cash += e.cash;
            c.net["hauling: loads (after fuel + driver)"] += e.cash;
            if (e.kind == haul::Event::Kind::back) rig_cond[e.rig] = std::max(0.0f, rig_cond[e.rig] - e.wear * 0.6f);
        }
        // check-ins: the driver's own answer (the first) for anything waiting
        for (Staff* s : haul::drivers(mm))
            while (!s->waiting.empty()) {
                const auto q = s->waiting.front();
                s->waiting.erase(s->waiting.begin());
                if (!q.choices.empty()) {
                    const auto ev = haul::settle(mm, s->id, q.choices[0].effects, rnd);
                    mm.cash += ev.cash;
                    c.net["hauling: road calls"] += ev.cash;
                }
            }
        // a second heavy bay once hauling has shown it pays (and the cash is there twice over)
        if (plans::can_buy(mm, "heavy_bay_2") == plans::Can::yes && c.net["hauling: loads (after fuel + driver)"] > 15000) {
            const auto all = plans::steps(mm);
            if (const plans::Step* st = plans::find(all, "heavy_bay_2"); st && mm.cash >= 2.0f * float(st->cost) && plans::buy(mm, "heavy_bay_2")) {
                c.net["hauling: heavy bays"] -= float(st->cost);
            }
        }
    });
    if (o.haul) cal::on_new_week([&](Mechanic& mm, int d) {
        if (!haul::open(mm) || rigs.empty()) return;
        static const std::vector<std::pair<std::string, std::string>> faces = [] {
            std::vector<std::pair<std::string, std::string>> v;
            for (int k = 0; k < 24; ++k) v.push_back({"drv_face_" + std::to_string(k), "Driver " + std::to_string(k)});
            return v;
        }();
        haul::weekly_driver_ads(mm, d, rnd, faces);
        for (int cn : rigs) {
            if (!haul::driver_of(mm, cn).empty()) continue;
            const auto ads = haul::driver_ads(mm);
            for (size_t k = 0; k < ads.size(); ++k)
                if (ads[k].who.base_pay <= haul::kFairBase * 1.5f + 50.0f * float(ads[k].who.rank) && haul::hire_driver(mm, k, d)) {
                    haul::assign(mm, ads[k].who.id, cn);
                    ++c.count["drivers hired"];
                    break;
                }
        }
        if (haul::dispatcher(mm)) { mm.cash -= haul::kDispatcherWeek; c.net["hauling: dispatcher"] -= haul::kDispatcherWeek; }
        haul::weekly_people(mm, d, rnd);
        haul::weekly_fleet(mm, d, rnd);
        haul::weekly(mm, d);
    });
    // Car shows (N2): the active player enters a restored vehicle in each class open to them, from Handy on.
    if (o.shows) cal::on_new_day([&](Mechanic& mm, int d) {
        if (mm.skill < 2 || !mm.chapter2_opened) return;
        const int n = (d - 1) / 28 + 1;
        if (carshow::show_day(n) != d) return;
        const carshow::Plan p = carshow::plan(n, o.december ? 12 : 6, {mm.chapter3_opened, mm.chapter4_opened, mm.chapter5_opened});
        int prize = 0, entries = 0;
        for (const auto cls : p.classes) {
            if (entries >= 2) break;
            ++entries;
            auto rv = carshow::rivals(p, cls, rnd);
            const int mine = std::clamp(int(55.0f + 7.0f * float(mm.skill) + 15.0f * U(g)), 0, 98);
            int place = 1;
            for (const auto& e : rv) if (e.score.total > mine) ++place;
            prize += carshow::class_prize(p, cls, place);
            if (place == 1 && mine >= 90) prize += p.best_in_show / 2;  // best in show about half the time a class win is this good
        }
        const float fees = float(entries * carshow::kEntryFee);
        mm.cash += float(prize) - fees;
        c.net["car shows"] += float(prize) - fees;
        ++c.count["shows"];
        const int prep = int(600.0f * who.pace);  // a wash, a polish and a part or two: about 10 minutes
        pending_secs += prep;
        c.mins["car shows"] += prep / 60.0;
    });
    // Rare hires and rare finds (audit): as main.cpp's day and week hooks. A rare hire is taken when a bay is free.
    auto have = [](const std::string&) { return true; };
    if (o.rare) cal::on_new_day([&](Mechanic& mm, int d) {
        if (!rarehires::planned(mm)) rarehires::plan(mm, d, {}, rnd);
        rarehires::day_check(mm, d);
        if (const std::string k = rarehires::asking(mm); !k.empty())
            if (!rarehires::take(mm, k, d)) rarehires::send(mm, k, d);
    });
    if (o.rare) cal::on_new_week([&](Mechanic& mm, int d) {
        rarehires::weekly(mm, d);
        const auto fw = rarefinds::weekly(mm, d, have, rnd);
        if (fw.offer) {
            c.finds_seen.push_back(fw.offer->id);
            if (mm.cash >= fw.offer->price * 1.5f) { mm.cash -= fw.offer->price; c.net["rare finds bought"] -= fw.offer->price; rarefinds::delivered(mm, fw.offer->id, d); }
            else rarefinds::declined(mm, fw.offer->id, d);
        }
    });
    // A hire's next job: a plain random customer at their rank, parts bought up front.
    auto crew_start = [&](Mechanic& mm, int bay, const Staff& s) {
        std::vector<const CarInfo*> pool = random_job_pool(cars, std::min(s.rank, mm.skill), true, o.december);
        pool.erase(std::remove_if(pool.begin(), pool.end(), [&](const CarInfo* ci) { return !vehicle_open(*ci, mm) || !def_of(ci->id); }),
                   pool.end());
        const CarInfo* ci = pick_vehicle(pool, U(g), U(g));
        if (!ci) return;
        ++c.vehicles[ci->id];
        JobTuning t{std::min(s.rank, 4), true, true, true, false, mm.owner};
        auto j = make_random_job(w.book, *def_of(ci->id), rnd, t);
        if (!j) return;
        const crew::JobSize size = crew::job_size(*j, *def_of(ci->id));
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
            const float sup = std::min(yours, econ::supplies(fee));  // as main.cpp's crew_job_done
            yours -= sup;
            c.supplies += sup;
            bills::on_fee(mm, yours);
            mm.cash += yours;
            c.crew_paid += p.theirs;
            c.crew_yours += yours;
            ++c.crew_jobs;
        }
    };
    // Bench time passes: the calendar, bills and the crew alongside.
    auto pass = [&](int secs) {
        if (o.crew && !crew::crew(m).empty()) {
            for (int s = 0; s < secs; ++s) {
                ++m.work_time;
                crew_second(m);
                if (s % 60 == 0) cal::tick(m, 12);
            }
            cal::tick(m, 12);
        } else
            for (int s = 0; s < secs; s += cal::kDaySeconds / 2) {
                m.work_time += std::min(cal::kDaySeconds / 2, secs - s);
                cal::tick(m, 12);
            }
    };
    auto mark = [&](const char* what) {
        for (const auto& mk : c.marks)
            if (mk.what == what) return;
        c.marks.push_back({what, hours(m), m.cash, c.jobs});
    };
    // What a part costs this player: a worn part repaired, or (buy_new) a new one.
    auto part_cost = [&](const PartDef& d, int condition) {
        if (condition <= 0 || U(g) < who.buy_new) return d.cost_max;  // condition 0: too far gone to repair
        return repair_cost(d, condition, 0);
    };
    int since_story = 0, idle_story = 0, since_flip = 0, comeback_secs = 0;
    const int kMaxJobs = 4000;
    for (int step = 0; step < kMaxJobs && !c.game_over; ++step) {
        int gate_act = -1;
        const Job* sj = story_next(jobs, m, cars, true, o.december, &gate_act);
        if (sj && !story_ready(m, *sj)) sj = nullptr;
        if (sj && sj->id >= kChapter2First && !is_december_job(sj->id) && !chapter3_job(sj->id) && !chapter4_job(sj->id) &&
            !chapter5_job(sj->id) && !m.chapter2_opened)
            m.chapter2_opened = true;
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
        float cost = 0, fee = 0, one_part = 0;
        int parts = 0, bolts = 0;
        bool is_service = false;
        float trade_delta = 0;
        if (sj) {
            const CarDef* def = def_of(sj->car_id);
            if (sj->id < kChapter2First && def) {
                for (const auto& q : sj->start) {
                    if (q.type != 0) { parts += 5; bolts += 20; continue; }
                    const PartDef* d = def->part(q.subject);
                    if (!d) continue;
                    ++parts;
                    bolts += int(d->bolts.size());
                    cost += part_cost(*d, q.condition);
                    one_part = std::max(one_part, d->cost_max);
                }
            } else {
                for (const auto& q : sj->start) { parts += q.type == 0 ? 1 : 8; bolts += q.type == 0 ? 4 : 30; }
                for (const auto& q : sj->complete) { parts += q.type == 0 ? 1 : 0; bolts += q.type == 0 ? 4 : 0; }
                cost = sj->fee * 0.76f * (1.0f + 0.3f * who.buy_new);  // the story fees pay about 1.3x their parts (I3)
                one_part = cost / float(std::max(1, parts));
            }
            fee = story_fee(*sj, true, m.owner);
            m.set_job_done(sj->id);
            c.jobs_done.push_back(sj->id);
            if (sj->id == rarehires::kTruckJob) rarehires::truck_done(m);
            count_job(m, false, U(g), special);
            ++c.story_jobs;
            idle_story = 0;
            since_story = 0;
        } else {
            std::vector<const CarInfo*> pool = random_job_pool(cars, m.skill, true, o.december);
            pool.erase(std::remove_if(pool.begin(), pool.end(), [&](const CarInfo* ci) { return !vehicle_open(*ci, m) || !def_of(ci->id); }),
                       pool.end());
            const CarInfo* ci = pick_vehicle(pool, U(g), U(g));
            if (!ci) { c.problems.push_back("no vehicle for a random job at skill " + std::to_string(m.skill)); break; }
            if (o.rare)
                if (const rarefinds::Find* vf = rarefinds::visit_due(m, cal::day(m), have, rnd)) {  // a visit in place of the customer
                    c.finds_seen.push_back(vf->id);
                    const auto a = rarefinds::visit_done(m, vf->id, cal::day(m));
                    if (!a.folder.empty()) {
                        if (m.cash >= a.price * 1.5f) { m.cash -= a.price; c.net["rare finds bought"] -= a.price; rarefinds::delivered(m, vf->id, cal::day(m)); }
                        else rarefinds::declined(m, vf->id, cal::day(m));
                    }
                }
            ++c.vehicles[ci->id];
            JobTuning t{m.skill, true, true, true, false, m.owner};
            std::optional<Job> j;
            is_service = false;
            if (o.service && U(g) < service::chance(m.skill)) { j = service::make(w.book, *def_of(ci->id), rnd, t); is_service = bool(j); }
            if (!j) j = make_random_job(w.book, *def_of(ci->id), rnd, t);
            if (!j) continue;
            int rebuilt = 0;
            float rebuilt_part = 0, rebuilt_secs = 0;
            for (const auto& q : j->start) {
                const PartDef* d = def_of(ci->id)->part(q.subject);
                if (!d) continue;
                ++parts;
                bolts += int(d->bolts.size());
                const float pc = part_cost(*d, q.condition);
                cost += pc;
                one_part = std::max(one_part, d->cost_max);
                if (q.condition > 0 && pc < d->cost_max) {  // repaired, not new: it may come back (R1)
                    ++rebuilt;
                    rebuilt_part = d->cost_max;
                    rebuilt_secs = 10.0f + 1.5f * float(d->bolts.size());
                }
            }
            if (rebuilt && U(g) < econ::comeback_chance(m, rebuilt)) {  // the free redo, a few weeks on: counted now
                ++c.comebacks;
                cost += rebuilt_part;
                c.comeback_cost += rebuilt_part;
                comeback_secs += int(rebuilt_secs * who.pace);
            }
            fee = j->fee;
            // Trades (T1): now and then a customer offers a part instead of some of the cash. A sensible player takes
            // it when cash plus the part's junkyard price is about the fee, or when the part is one they'll use
            // (a third of the time: it saves buying that part new).
            if (o.trades && !is_service && trades::due(U(g))) {
                trades::Goods goods;
                goods.skill = m.skill;
                for (int k = 0; k < 6; ++k) {
                    const CarInfo& pick = cars[std::min(cars.size() - 1, size_t(U(g) * float(cars.size())))];
                    if (const CarDef* d = def_of(pick.id)) goods.cars.push_back({pick.id, d, false});
                }
                if (auto off = trades::make(goods, fee, trades::Regard::normal, false, rnd)) {
                    ++c.count["trades offered"];
                    const bool use = U(g) < 0.33f;
                    const float got = off->cash + (use ? off->new_price * 0.8f : off->scrap);
                    if (use || got >= fee * 0.95f) {
                        ++c.count["trades taken"];
                        trade_delta = got - fee;  // vs the cash-only choice
                    }
                }
            }
            count_job(m, true, U(g));
            ++c.random_jobs;
            ++since_story;
            ++idle_story;
        }
        if (parts == 0) parts = 1;
        if (U(g) < who.wrong_part) { cost += one_part * 0.5f; c.wasted += one_part * 0.5f; }  // half back on the returned part
        // --- the money and the time
        Ledger& L = c.ledger[std::clamp(m.skill, 0, 4)][sj ? 1 : 0];
        L.jobs += 1;
        L.fee += fee;
        L.parts += cost;
        m.cash -= cost;
        const float sup = econ::supplies(fee);
        fee -= sup;
        c.supplies += sup;
        bills::on_fee(m, fee);
        m.cash += fee + trade_delta;
        {
            const std::string kind = sj ? (special ? "story specials" : "story jobs") : is_service ? "service jobs" : "random jobs";
            c.net[kind + ": fee"] += fee + sup;
            c.net[kind + ": parts"] -= cost;
            c.net["shop supplies"] -= sup;
            if (trade_delta != 0) c.net["trades (vs cash)"] += trade_delta;
            c.mins[kind] += float(parts * 10 + (bolts * 3) / 2) * who.pace / 60.0f + comeback_secs / 60.0f;
            ++c.count[kind];
        }
        const float before_bills = m.cash;
        ++c.jobs;
        const int secs = int(float(parts * 10 + (bolts * 3) / 2) * who.pace) + comeback_secs + pending_secs;
        comeback_secs = 0;
        pending_secs = 0;
        L.nparts += parts;
        L.bolts += bolts;
        L.secs += secs;
        pass(secs);
        bills::settle(m);
        L.bills += before_bills - m.cash;
        // --- the Mekada test's fee, when everything else is done (W2)
        if (mekada_test_ready(m, jobs) && !econ::mekada_fee_paid(m) && m.cash >= econ::tuning().mekada_fee * (who.name == "careful" ? 1.3f : 1.0f)) {
            econ::pay_mekada_fee(m);
            c.mekada_fee = econ::tuning().mekada_fee;
        }
        if (const int test = rank_test_due(m, jobs); test >= 2) m.stats["rank_test_" + std::to_string(test)] = 1;  // R3: passes its tests
        check_skill_enhanced(m, jobs);
        // --- grow the shop
        if (m.chapter2_opened && bays::full(m) < bays::kMaxBays) {
            const int price = bays::build_price(bays::full(m));
            if (m.cash >= who.build_at * float(price) && m.skill >= bays::build_rank(bays::full(m)) && bays::build(m)) {
                ++c.bays_built;
                L.bays += price;
            }
        }
        // --- Shop Plans: the Heavy Bay (Chapter 5 and RVs wait for it) and Air Tools, when the cash is there
        for (const char* id : {"heavy_bay", "air_tools"}) {
            const auto all = plans::steps(m);
            const plans::Step* st = plans::find(all, id);
            if (st && m.chapter2_opened && m.cash >= (std::string(id) == "heavy_bay" ? 1.2f : who.build_at) * float(st->cost) && plans::can_buy(m, id) == plans::Can::yes &&
                plans::buy(m, id))
                L.bays += st->cost;
        }
        // --- a car flip now and then: a lot car bought, fixed and sold (a rough stand-in for the lot and auctions)
        if (who.flip_every > 0 && ++since_flip >= int(who.flip_every) && m.chapter2_opened) {
            const float price = 1500.0f + 1500.0f * float(m.skill) * (0.6f + 0.8f * U(g));
            const float fix = price * (0.3f + 0.3f * U(g)) * (1.0f + 0.5f * who.buy_new);
            if (m.cash > 2.0f * (price + fix)) {
                since_flip = 0;
                m.cash -= price + fix;
                pass(int(900.0f * who.pace));  // about 15 minutes in the bay
                const float sale = (price + fix) * (0.95f + 0.4f * U(g));
                m.cash += sale;
                c.flip_profit += sale - price - fix;
                ++c.flips;
                bills::settle(m);
            }
        }
        c.low_cash = std::min(c.low_cash, double(m.cash));
        c.peak_cash = std::max(c.peak_cash, double(m.cash));
        const int h = int(hours(m));
        if (!c.cash_at_hour.count(h)) c.cash_at_hour[h] = m.cash;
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
        if (story_all && m.skill >= 4) {
            mark("Everything");
            c.everything = true;
            if (c.everything_at < 0) c.everything_at = hours(m);
            if (hours(m) >= c.everything_at + double(o.after_hours)) break;
            idle_story = 0;
        }
        // --- dead ends: the story waits on something that never comes
        if (idle_story >= 400) {
            const Job* next = story_next(jobs, m, cars, true, o.december);
            char b[220];
            std::snprintf(b, sizeof b, "story stalled: 400 random jobs without a story job (skill %d, gate act %d, next %d, cash $%.0f)",
                          m.skill, gate_act, next ? next->id : -1, double(m.cash));
            c.problems.push_back(b);
            break;
        }
    }
    c.hours = hours(m);
    {  // economy audit: the rest of the money by system
        double bays_spent = 0;
        for (const auto& lv : c.ledger) for (const auto& k : lv) bays_spent += k.bays;
        c.net["crew jobs: your share (after supplies)"] += c.crew_yours;
        c.net["crew jobs: parts + botches"] -= c.crew_parts;
        c.net["car flips"] += c.flip_profit;
        c.mins["car flips"] += c.flips * 15.0 * who.pace;
        const double paid = m.stats.count("bills_paid") ? m.stats.at("bills_paid") : 0.0;
        c.net["power, rent, equipment service"] -= paid - c.shop_out;
        c.net["extra shops: weekly profit"] += c.shop_in;
        c.net["extra shops: weekly loss"] -= c.shop_out;
        c.net["extra shops: down payments"] -= c.shop_down;
        for (int k = 0; k < locs::count(m); ++k) c.shop_resale += locs::sell_value(m, k);
        c.net["bays + Shop Plans"] -= bays_spent;
        c.net["Mekada fee"] -= c.mekada_fee;
        c.count["rigs"] = int(rigs.size());
        for (const auto& k : rarehires::met(m)) c.rare_met.push_back(k);
    }
    if (!c.everything && c.problems.empty() && !c.game_over)
        c.problems.push_back("ran out of steps (" + std::to_string(kMaxJobs) + " jobs) before finishing everything");
    if (c.game_over && !o.owner) c.problems.push_back("game over in Standard mode");
    cal::clear_hooks();
    return c;
}

}  // namespace gh::sim
