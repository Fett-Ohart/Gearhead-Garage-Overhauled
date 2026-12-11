#include "jobs.h"

TEST(jobs_load_and_flow) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    auto jobs = gh::load_jobs(p);
    CHECK(jobs.size() == 31);
    const gh::Job* first = gh::find_job(jobs, 0);
    CHECK(first && first->car_id == 4 && first->fee == 100.0f && first->difficulty() == "Easy");
    if (!first) return;
    CHECK(first->request().find("Back Left Fender") != std::string::npos);
    CHECK(first->hints().size() == 5 && first->thanks() && first->images.size() == 18);
    CHECK(first->legal[0] && !first->legal[1] && first->legal[2] && !first->legal[3]);
    // The customer's car: stock and perfect except the fender (105) at grade 1.
    gh::CarDef d;
    std::string err;
    CHECK(gh::load_cardef(p, "Mustang", d, err));
    gh::Auto a(d);
    gh::setup_job_car(*first, a);
    CHECK(a.find(105) && a.find(105)->condition == 1 && a.find(1)->condition == 3);
    CHECK(gh::car_complete(a, 0));
    CHECK(!gh::job_done(*first, a));
    a.find(105)->condition = 3;
    CHECK(gh::job_done(*first, a));
    // A job that starts with a part missing (the windshield, 101).
    const gh::Job* glass = gh::find_job(jobs, 6);
    CHECK(glass != nullptr);
    if (!glass) return;
    gh::Auto b(d);
    gh::setup_job_car(*glass, b);
    CHECK(!b.is_fitted(101) && !gh::car_complete(b, 0) && gh::car_complete(b, 1) && !gh::job_done(*glass, b));
    CHECK(b.attach(101, 3));
    CHECK(gh::job_done(*glass, b));
    // Jobs come in id order; finished ones are skipped.
    gh::Mechanic m;
    auto cars = gh::list_cars(p);
    CHECK(gh::next_job(jobs, m, cars) == first);
    m.set_job_done(0);
    const gh::Job* second = gh::next_job(jobs, m, cars);
    CHECK(second && second->id == 1);
    for (const auto& j : jobs) m.set_job_done(j.id);
    CHECK(gh::next_job(jobs, m, cars) == nullptr);
}

#include "junkyard.h"

TEST(junkyard_stock_and_prices) {
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::PartsBank bank;
    bank.car_id = d.id;
    int calls = 0;
    gh::stock_yard(d, bank, [&] { return (calls++ % 2) ? 0.9f : 0.1f; });
    CHECK(!bank.yard.empty());
    for (const auto& p : bank.yard) {
        const gh::PartDef* pd = d.part(p.id);
        CHECK(pd && !pd->custom && p.condition >= 0 && p.condition <= 2 && p.car_id == d.id);
        CHECK(gh::yard_price(*pd, p) >= gh::junk_value(*pd, p.condition, p.wiggle));
    }
    size_t n = bank.yard.size();
    gh::stock_yard(d, bank, [] { return 0.0f; });  // a stocked yard is left alone
    CHECK(bank.yard.size() == n);
    size_t total = 0;
    for (int r = 1; r <= 3; ++r) {
        auto list = gh::yard_parts(d, bank, r);
        for (size_t i : list) CHECK(int(d.part(bank.yard[i].id)->region) == r);
        total += list.size();
    }
    CHECK(total == n);
}
