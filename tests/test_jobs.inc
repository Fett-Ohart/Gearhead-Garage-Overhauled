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
        gh::OwnedPart best = p;  // even a like-new yard part with a good wiggle stays under the Catalog price
        best.condition = 3;
        best.wiggle = 0.1f;
        CHECK(pd->cost_max <= 0 || gh::yard_price(*pd, best) <= std::round(pd->cost_max * 0.85f));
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

#include "auction.h"

TEST(auction_bidding) {
    CHECK(gh::round5(123.0f) == 120 && gh::round5(126.0f) == 125 && gh::round5(129.9f) == 125 && gh::round5(130) == 130);
    gh::Auction a;
    float r = 0.5f;
    auto rnd = [&] { return r; };
    a.start(gh::Auction::Mode::buying, 2000, rnd);
    CHECK(a.open() && a.price() == 400 && a.asking() == 480 && !a.has_bids());
    CHECK(a.player_bid() && a.player_high() && a.price() == 480);
    CHECK(!a.player_bid());  // already highest
    // The floor bids up to its limits (here 2000 * 0.725), then the hammer falls.
    for (int i = 0; i < 2000 && a.open(); ++i) a.tick(0.25f, rnd);
    CHECK(!a.open() && a.has_bids() && !a.player_high());
    CHECK(a.price() <= 1450 && a.price() > 1200);
    CHECK(a.price() % 5 == 0);
    CHECK(!a.player_bid());  // closed
    // Selling: the player can't bid, the floor pays more for a good car.
    gh::Auction s;
    s.start(gh::Auction::Mode::selling, 2000, rnd);
    CHECK(!s.player_bid());
    for (int i = 0; i < 2000 && s.open(); ++i) s.tick(0.25f, rnd);
    CHECK(s.price() > 1600 && s.price() <= 1900);
    CHECK(s.override_fee() == gh::round5(float(s.price()) * 0.05f));
}

#include "jobgen.h"

TEST(random_jobs) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::CommentBook book;
    CHECK(gh::load_comments(p, book));
    CHECK(std::count_if(book.customers.begin(), book.customers.end(), [](const auto& c) { return !c.added; }) == 29 && book.vars.count("ThankYou") && book.vars.at("Somewhat1").kind == "CondRange");
    CHECK(book.part_dam.size() == 4 && book.part_gone.size() == 4 && book.region_perc.size() == 6);
    CHECK(book.symptom["Engine"].size() == 4);  // the "Sympton:" line is skipped like the original
    CHECK(book.customers[0].happy == "fonz-h.jpg" && book.customers[0].thank == "Way to go, daddi-o!");
    // Variables: CondRange by condition, PercRange by share, RegionName by region, %PartName.
    auto r0 = [] { return 0.0f; };
    CHECK(gh::expand_comment(book, "%Somewhat1 %Damaged", {"", 0, 0.0f, 0}, r0) == "Extremely damaged");
    CHECK(gh::expand_comment(book, "%ANumberOf in the %Region. %PartName", {"Hood", 2, 3, 0.9f}, r0) ==
          "Tons of in the body. Hood");
    // Jobs on the Mustang: always something to do, a fee, faces, and a car that's not complete yet.
    gh::CarDef d;
    std::string err;
    CHECK(gh::load_cardef(p, "Mustang", d, err));
    uint32_t seed = 12345;
    auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / 16777216.0f; };
    int made = 0;
    for (int i = 0; i < 200; ++i) {
        auto j = gh::make_random_job(book, d, rnd);
        if (!j) continue;
        ++made;
        CHECK(j->id == gh::kRandomJobId && j->car_id == d.id && !j->start.empty() && j->fee > 0);
        CHECK(j->images.size() == 2 && p.exists(j->images[0]) && p.exists(j->images[1]));
        CHECK(!j->request().empty() && j->request().find('%') == std::string::npos && j->thanks());
        gh::Auto a(d);
        gh::setup_job_car(*j, a);
        CHECK(!gh::job_done(*j, a));
        auto back = gh::job_from_json(gh::job_to_json(*j));
        CHECK(back && back->start.size() == j->start.size() && back->fee == j->fee && back->request() == j->request());
        if (i == 0) std::printf("    sample: %s ($%.0f)\n", j->request().c_str(), double(j->fee));
    }
    CHECK(made > 190);
}

TEST(start_engine) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::CarDef d;
    std::string err;
    CHECK(gh::load_cardef(p, "Mustang", d, err));
    gh::Auto a(d);
    a.fill_stock(3);
    CHECK(gh::engine_start(a) == gh::EngineStart::runs);
    a.find(1)->condition = 1;  // a worn block alone doesn't stop it (average still 2 or more)
    CHECK(gh::engine_start(a) == gh::EngineStart::runs);
    for (const auto& f : a.fitted())
        if (d.part(f.id)->region == gh::Region::engine) a.find(f.id)->condition = 1;
    CHECK(gh::engine_start(a) == gh::EngineStart::false_start);
    a.fill_stock(3);
    int starter = -1;
    for (const auto& pd : d.parts) if (pd.special == 2) starter = pd.id;
    CHECK(starter >= 0);
    std::vector<gh::FittedPart> parts;
    for (const auto& f : a.fitted()) if (f.id != starter) parts.push_back(f);
    a.set_fitted(parts);
    CHECK(gh::engine_start(a) == gh::EngineStart::no_starter);
    a.fill_stock(3);
    parts.clear();
    for (const auto& f : a.fitted()) if (d.part(f.id)->name != "Carb") parts.push_back(f);
    a.set_fitted(parts);
    CHECK(gh::engine_start(a) == gh::EngineStart::false_start);  // engine not complete
}

TEST(random_jobs_every_car_finishable) {
    // Endless jobs after the story: every official car gets random jobs, and a car put back to perfect stock
    // always finishes them.
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::CommentBook book;
    CHECK(gh::load_comments(p, book));
    uint32_t seed = 777;
    auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / 16777216.0f; };
    for (const auto& info : gh::list_cars(p)) {
        gh::CarDef d;
        std::string err;
        CHECK(gh::load_cardef(p, info.folder, d, err));
        int made = 0, finished = 0;
        for (int i = 0; i < 40; ++i) {
            auto j = gh::make_random_job(book, d, rnd);
            if (!j) continue;
            ++made;
            gh::Auto a(d);
            gh::setup_job_car(*j, a);
            a.fill_stock(3);
            if (gh::job_done(*j, a)) ++finished;
        }
        if (made < 35 || finished != made) SDL_Log("random jobs on %s: %d made, %d finished", info.folder.c_str(), made, finished);
        CHECK(made >= 35 && finished == made);
    }
}

TEST(rotate_matrix) {
    gh::Mat4 r = gh::rotate({0, 0, 1}, 1.5707963f);
    gh::Vec3 v = r.point({1, 0, 0});
    CHECK(std::fabs(v.x) < 1e-5f && std::fabs(v.y - 1) < 1e-5f && std::fabs(v.z) < 1e-5f);
}

TEST(random_jobs_enhanced) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::CommentBook book;
    CHECK(gh::load_comments(p, book));
    gh::CarDef d;
    std::string err;
    CHECK(gh::load_cardef(p, "Mustang", d, err));
    // All switches off = the very same jobs as the original's way (same dice, same results).
    uint32_t s1 = 99, s2 = 99;
    auto r1 = [&] { s1 = s1 * 1664525u + 1013904223u; return float(s1 >> 8) / 16777216.0f; };
    auto r2 = [&] { s2 = s2 * 1664525u + 1013904223u; return float(s2 >> 8) / 16777216.0f; };
    for (int i = 0; i < 50; ++i) {
        auto a = gh::make_random_job(book, d, r1), b = gh::make_random_job(book, d, r2, gh::JobTuning{4, false, false, false});
        CHECK(a && b && a->fee == b->fee && a->request() == b->request() && a->start.size() == b->start.size());
    }
    // Enhanced at each skill level: pay and job size grow, never under the minimum, always finishable.
    float fee_sum[5] = {}, parts_sum[5] = {};
    for (int skill = 0; skill <= 4; ++skill) {
        uint32_t seed = 7;
        auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / 16777216.0f; };
        for (int i = 0; i < 300; ++i) {
            auto j = gh::make_random_job(book, d, rnd, gh::JobTuning{skill, true, true, true});
            if (!j) { CHECK(false); continue; }
            CHECK(j->fee >= gh::kMinFee);
            CHECK(j->request().find("  ") == std::string::npos && j->request().find('%') == std::string::npos);
            CHECK(j->request().find("one or two my") == std::string::npos && j->request().find("a few my") == std::string::npos);
            gh::Auto a(d);
            gh::setup_job_car(*j, a);
            CHECK(!gh::job_done(*j, a));
            fee_sum[skill] += j->fee;
            parts_sum[skill] += float(j->start.size());
        }
    }
    CHECK(fee_sum[4] > fee_sum[0] * 1.3f && fee_sum[2] > fee_sum[0]);  // economy I1: flatter labor, bigger jobs up top
    CHECK(parts_sum[4] > parts_sum[0] * 1.2f);
    CHECK(gh::pay_factor(0) == 1.0f && gh::pay_factor(4) == 1.8f && gh::pay_factor(9) == 1.8f && gh::big_job_chance(0) == 0.0f);
}

TEST(tidy_request_words) {
    CHECK(gh::tidy_request("I'm not sure, but my son says  You'll have to fix it.") ==
          "I'm not sure, but my son says you'll have to fix it.");
    CHECK(gh::tidy_request("Listen here sonny,  I need it.") == "Listen here sonny, I need it.");
    CHECK(gh::tidy_request("Hey there!  The hood is gone.") == "Hey there! The hood is gone.");
    CHECK(gh::tidy_request("One or two my body parts are hosed, and a few the wheels.") ==
          "One or two of my body parts are hosed, and a few of the wheels.");
    CHECK(gh::tidy_request("I need you're help right away! There's a lot of damaged parts.") ==
          "I need your help right away! There are a lot of damaged parts.");
    CHECK(gh::tidy_request("And there's one or two damaged parts.") == "And there are one or two damaged parts.");
    CHECK(gh::tidy_request("Fine as it is.") == "Fine as it is.");
}

TEST(new_customer_faces) {
    gh::AssetPack p;
    if (!p.open(GH_DEFAULT_ASSETS)) return;
    gh::CommentBook book;
    CHECK(gh::load_comments(p, book));
    int added = 0, original = 0;
    for (const auto& c : book.customers) {
        (c.added ? added : original) += 1;
        if (c.added) CHECK(p.exists("jobs/random/" + c.happy) && p.exists("jobs/random/" + c.sad));
    }
    CHECK(original == 29);
    // the story's own new faces are in the pack, with upscaled copies
    for (const char* f : {"hank-s.jpg", "hank-h.jpg", "pickett-s.jpg", "pickett-h.jpg"}) {
        CHECK(p.exists(std::string("jobs/random/") + f));
        CHECK(p.exists(std::string("hd/jobs/random/") + f));
    }
    // original-mode jobs never pick an added customer
    gh::CarDef def;
    std::string err;
    const auto cars = gh::list_cars(p);
    if (cars.empty() || !gh::load_cardef(p, cars[0].folder, def, err)) return;
    std::mt19937 g(5);
    std::uniform_real_distribution<float> U(0, 1);
    auto rnd = [&] { return U(g); };
    for (int n = 0; n < 300; ++n) {
        auto j = gh::make_random_job(book, def, rnd, {});
        if (!j) continue;
        for (const auto& c : book.customers)
            if (c.added) CHECK(j->images.empty() || j->images[0].find(c.sad) == std::string::npos);
    }
}
