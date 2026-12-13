// Enhanced dyno (dyno.h): who may go on it, what the sheet says, the curve, the save file, a current sheet.
#include "dyno.h"

TEST(dyno_sheet_runs_and_saves) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) return;
    gh::load_kind_profiles(p);
    gh::load_vehicle_perf(p);
    std::string err;
    int checked = 0;
    for (const char* folder : {"Mustang", "torino", "escort", "dodge_charger_2006", "suzuki_hayabusa", "peterbilt_379", "airstream_bambi"}) {
        gh::CarDef d;
        if (!gh::load_cardef(p, folder, d, err)) continue;
        ++checked;
        gh::Auto a(d);
        a.fill_stock(3);
        const bool engine = gh::kind_profile(d).engine;
        CHECK(gh::dyno_refusal(a).empty() == engine);  // a camper has nothing to run
        if (!engine) continue;
        const gh::DynoSheet s = gh::dyno_run(a, {}, 7, 1234);
        const gh::Perf now = gh::perf_scores(a);
        CHECK(s.ran() && s.hp == now.hp && s.factory == gh::stock_horsepower(d) && s.run == 1234);
        CHECK(s.curve.size() == size_t(gh::kDynoPoints) && s.redline > s.peak_rpm && s.peak_rpm > 0);
        float top = 0;
        for (float v : s.curve) { CHECK(v > 0 && v <= 1.0f + 1e-5f); top = std::max(top, v); }
        CHECK(std::fabs(top - 1.0f) < 1e-5f);                              // the peak reads the car's horsepower
        CHECK(s.curve.front() < 0.6f && s.curve.back() < 0.95f);           // builds, peaks, falls off at redline
        CHECK(gh::dyno_current(s, now) && gh::dyno_price_factor(s, now) > 1.0f);
        {   // a horsepower ask the sheet proves earns a tip; short of it, or an old sheet, nothing
            gh::Job job;
            gh::Job::Extra e;
            e.kind = gh::Job::Extra::perf;
            e.a = 0;
            e.b = s.hp;
            e.pay = 400;
            job.extras.push_back(e);
            CHECK(gh::dyno_tip(job, s, now) == 100);
            job.extras[0].b = s.hp + 1;
            CHECK(gh::dyno_tip(job, s, now) == 0);
            job.extras[0].b = s.hp;
            job.extras[0].pay = 20;
            CHECK(gh::dyno_tip(job, s, now) == 40);
            CHECK(gh::dyno_tip(job, gh::DynoSheet{}, now) == 0);
        }
        CHECK(gh::dyno_line(s) == "Dyno " + std::to_string(s.hp) + " hp (stock " + std::to_string(s.factory) + ")");
        // a part off: the car won't run (or no longer scores what the sheet says)
        gh::Auto b = a;
        for (const auto& f : std::vector<gh::FittedPart>(b.fitted()))
            if (const gh::PartDef* pd = d.part(f.id); pd && pd->region == gh::Region::engine && b.can_remove(f.id)) { b.remove(f.id); break; }
        CHECK(!gh::dyno_refusal(b).empty());
        // a worn engine reads lower, so repairs show on the dyno
        gh::Auto w = a;
        for (auto& f : std::vector<gh::FittedPart>(w.fitted()))
            if (const gh::PartDef* pd = d.part(f.id); pd && pd->region == gh::Region::engine) w.find(f.id)->condition = 1;
        const gh::DynoSheet ws = gh::dyno_run(w, {}, 7, 0);
        CHECK(ws.hp < s.hp);
        CHECK(!gh::dyno_current(s, gh::perf_scores(w)) && gh::dyno_price_factor(s, gh::perf_scores(w)) == 1.0f);
        // diesels turn slow, bikes fast
        if (std::string(folder) == "peterbilt_379") CHECK(s.redline <= 3000);
        if (std::string(folder) == "suzuki_hayabusa") CHECK(s.redline >= 9000);
        // saved with the car and read back the same; a broken curve reads as never run
        gh::Mechanic m;
        m.name = "Dyno";
        gh::OwnedCar oc;
        oc.car_id = d.id;
        oc.dyno = s;
        m.cars.push_back(oc);
        auto back = gh::Mechanic::from_json(m.to_json());
        CHECK(back && back->cars.size() == 1);
        if (back && !back->cars.empty()) {
            const gh::DynoSheet& r = back->cars[0].dyno;
            CHECK(r.hp == s.hp && r.factory == s.factory && r.handling == s.handling && r.looks == s.looks && r.comfort == s.comfort);
            CHECK(r.peak_rpm == s.peak_rpm && r.redline == s.redline && r.curve.size() == s.curve.size());
            CHECK(std::fabs(r.curve[10] - s.curve[10]) < 1e-4f);
        }
        auto j = m.to_json();
        j["cars"][0]["dyno"]["curve"] = nlohmann::json::array({0.5});
        auto broken = gh::Mechanic::from_json(j);
        CHECK(broken && !broken->cars.empty() && !broken->cars[0].dyno.ran());
        m.cars[0].dyno = gh::DynoSheet{};
        CHECK(!m.to_json()["cars"][0].contains("dyno"));                  // never run: nothing in the save
    }
    CHECK(checked >= 3);
    gh::reset_vehicle_perf();
    gh::reset_kind_profiles();
}
