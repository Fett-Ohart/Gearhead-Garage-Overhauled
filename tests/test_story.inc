// Chapter 2 story jobs (data/story/chapter2.json): every job can be finished, within its budget, and pays well.
#include "egghunt.h"
#include <set>

#include "career.h"

namespace {

struct StorySolve { bool ok = false; float cost = 0; std::string why; };

// A plain mechanic's way through the job: take off whatever is in the way of the parts the customer wants,
// put the wanted parts and the stock parts back on bottom-up, and repair everything to green.
StorySolve solve_story_job(const gh::Job& j, const gh::CarDef& def) {
    StorySolve out;
    gh::Auto car(def);
    gh::setup_job_car(j, car);
    gh::extras_setup(j, car);
    std::map<int, int> start;
    for (const auto& f : car.fitted()) start[f.id] = f.condition;
    std::set<int> need, forbid;
    for (const auto& r : j.complete) if (r.type == 0) need.insert(r.subject);
    for (const auto& e : j.extras) {
        if (e.kind == gh::Job::Extra::upgrade) need.insert(e.a);
        if (e.kind == gh::Job::Extra::wheels || e.kind == gh::Job::Extra::perf || e.kind == gh::Job::Extra::upgrade) need.insert(e.parts.begin(), e.parts.end());  // a package (K1): all of it
        if (e.kind == gh::Job::Extra::remove) forbid.insert(e.a);
    }
    std::set<int> drop(forbid.begin(), forbid.end());
    for (int n : need) {
        const gh::PartDef* nd = def.part(n);
        for (const auto& f : car.fitted())
            if (f.id != n && nd && nd->mutex && (def.part(f.id)->mutex & nd->mutex)) drop.insert(f.id);
    }
    for (bool grew = true; grew;) {
        grew = false;
        for (const auto& f : car.fitted()) {
            if (drop.count(f.id)) continue;
            for (int d : def.part(f.id)->attach_dep)
                if (drop.count(d)) { drop.insert(f.id); grew = true; break; }
        }
    }
    std::vector<gh::FittedPart> keep;
    for (const auto& f : car.fitted()) if (!drop.count(f.id)) keep.push_back(f);
    car.set_fitted(keep);
    gh::Auto stock(def);
    stock.fill_stock(3);
    auto clashes_with_need = [&](int id) {
        const gh::PartDef* d = def.part(id);
        for (int n : need) if (n != id && d->mutex && def.part(n) && (def.part(n)->mutex & d->mutex)) return true;
        return false;
    };
    for (int pass = 0; pass < 400; ++pass) {
        bool any = false;
        for (int n : need) if (!car.is_fitted(n) && car.can_attach(n)) { car.attach(n, 3); any = true; }
        if (any) continue;
        for (const auto& f : stock.fitted())
            if (!car.is_fitted(f.id) && !forbid.count(f.id) && !clashes_with_need(f.id) && car.can_attach(f.id)) { car.attach(f.id, 3); any = true; }
        if (any) continue;
        for (const auto& p : def.parts)  // then any other regular part that still goes on (whole car complete)
            if (!p.custom && !car.is_fitted(p.id) && !forbid.count(p.id) && !clashes_with_need(p.id) && car.can_attach(p.id)) { car.attach(p.id, 3); any = true; break; }
        if (!any) break;
    }
    for (const auto& f : std::vector<gh::FittedPart>(car.fitted())) {
        auto it = start.find(f.id);
        const gh::PartDef* d = def.part(f.id);
        out.cost += it == start.end() ? gh::Catalog::price(*d) : gh::repair_cost(*d, it->second, f.wiggle);
        car.find(f.id)->condition = 3;
    }
    for (int n : need)  // a kit job on a car without its kit (a pack with parts/, the plain car) has no such part
        if (!car.is_fitted(n)) out.why += "can't fit " + (def.part(n) ? def.part(n)->name : "part " + std::to_string(n)) + "; ";
    if (!gh::job_done(j, car)) out.why += "not done; ";
    gh::Mechanic m;
    for (const auto& e : j.extras) {
        if (e.kind == gh::Job::Extra::decal) m.job_decals.push_back({e.a, e.b});
        if (e.kind == gh::Job::Extra::paint) m.job_paint = e.a;
    }
    if (!gh::extras_done(j, car, m)) out.why += "extras; ";
    out.ok = out.why.empty();
    return out;
}

}  // namespace

TEST(story_jobs_can_be_finished) {
    gh::AssetPack pack;
    if (!pack.open(GH_DEFAULT_ASSETS)) return;
    gh::load_vehicle_perf(pack);  // as the game does: horsepower asks are checked against each vehicle's own figure
    const auto cars = gh::list_cars(pack);
    std::vector<gh::Job> jobs;
    std::string err;
    std::vector<gh::Job> shipped;
    if (!gh::load_story(pack, cars, shipped, err)) { std::printf("  story: %s\n", err.c_str()); CHECK(false); return; }
    std::set<int> ids;
    for (const auto& j : shipped) {
        ids.insert(j.id);
        const gh::CarInfo* info = gh::find_car(cars, j.car_id);
        gh::CarDef def;
        if (!info || !gh::load_cardef(pack, info->folder, def, err)) { CHECK(false); continue; }
        gh::apply_parts_kit(pack, info->folder, def);  // as load_story does: kit jobs want kit parts (a pack with parts/)
        gh::Auto in(def);
        gh::setup_job_car(j, in);
        gh::Mechanic fresh;
        CHECK(!gh::job_done(j, in) || j.paint >= 0 || !gh::extras_done(j, in, fresh));  // never done on arrival
        const StorySolve s = solve_story_job(j, def);
        const float ratio = s.cost > 0 ? j.fee / s.cost : 99;
        if (std::getenv("GH_STORY_REPORT"))
            std::printf("  job %d %s fee %.0f cost %.0f (x%.1f)%s%s\n", j.id, info->folder.c_str(), double(j.fee), double(s.cost), double(ratio),
                        j.budget > 0 ? (" budget " + std::to_string(int(j.budget))).c_str() : "", s.ok ? "" : (" FAIL " + s.why).c_str());
        if (!s.ok) std::printf("  job %d: %s\n", j.id, s.why.c_str());
        CHECK(s.ok);
        CHECK(j.budget <= 0 || s.cost <= j.budget);       // budget jobs can be done for the money
        CHECK(ratio >= 1.15f);                             // and every job pays over the parts (economy I3: about a third less than before)
        CHECK(!j.request().empty() && j.thanks() && !j.hints().empty());
        for (const auto& p : j.phases) CHECK(p.text.find("  ") == std::string::npos);
        if (gh::is_december_job(j.id)) CHECK(j.car_id == gh::kSantaCarId);
    }
    if (std::getenv("GH_STORY_REPORT")) std::printf("  %zu story jobs\n", shipped.size());
    gh::reset_vehicle_perf();
}

TEST(holiday_arcs_come_on_their_holiday_in_order) {
    std::vector<gh::CarInfo> cars(1);
    cars[0].folder = "coachman_hearse";
    cars[0].id = 400;
    std::vector<gh::Job> jobs(3);
    const int ids[] = {gh::kHolidayFirst, gh::kHolidayFirst + 1, 120};
    for (int i = 0; i < 3; ++i) { jobs[size_t(i)].id = ids[i]; jobs[size_t(i)].car_id = 400; }
    jobs[0].holiday = jobs[1].holiday = "halloween";
    gh::Mechanic m;
    CHECK(gh::holiday_next(jobs, m, cars, "") == nullptr);           // not a holiday
    CHECK(gh::holiday_next(jobs, m, cars, "easter") == nullptr);     // not its holiday
    const gh::Job* j = gh::holiday_next(jobs, m, cars, "halloween");
    CHECK(j && j->id == gh::kHolidayFirst);
    m.set_job_done(gh::kHolidayFirst);
    j = gh::holiday_next(jobs, m, cars, "halloween");
    CHECK(j && j->id == gh::kHolidayFirst + 1);                     // then the next one in the run
    m.set_job_done(gh::kHolidayFirst + 1);
    CHECK(gh::holiday_next(jobs, m, cars, "halloween") == nullptr);  // the run is done
    // the ordinary story never hands out a holiday job
    gh::Mechanic fresh;
    const gh::Job* s = gh::story_next(jobs, fresh, cars, true, false);
    CHECK(!s || !gh::holiday_job(s->id));
}

TEST(easter_egg_hunt_marks_and_counts) {
    gh::Mechanic m;
    CHECK(gh::egghunt::found(m, 1551) == 0u);
    gh::egghunt::set_found(m, 1551, 0);
    gh::egghunt::set_found(m, 1551, 3);
    gh::egghunt::set_found(m, 1551, 3);
    CHECK(gh::egghunt::count(gh::egghunt::found(m, 1551)) == 2);
    CHECK(gh::egghunt::found(m, 1550) == 0u);
    const gh::Model egg = gh::egghunt::egg_model(2);
    CHECK(egg.parts.size() == 2 && egg.vertices.size() % 3 == 0 && !egg.vertices.empty());
    CHECK(egg.max.y > 2 * gh::egghunt::kHalfHeight - 0.1f && egg.min.y >= 0);
}

TEST(winter_brings_more_salt_rust) {
    int summer = 0, winter = 0;
    for (int i = 0; i < 1000; ++i) {
        summer += gh::random_arrival_worn(float(i) / 1000.0f) > 0;
        winter += gh::random_arrival_worn(float(i) / 1000.0f, 0.65f) > 0;
    }
    CHECK(summer == 150 && winter > summer + 100 && winter < 400);
}
