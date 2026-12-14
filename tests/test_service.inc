// Gap-check N4 (src/service.h): quick service jobs: the right parts, a small fee, the talk tag, no part for no job.
#include "service.h"

TEST(service_jobs) {
    gh::CarDef d;
    d.id = 77;
    d.name = "Test";
    auto add = [&](int id, const char* name, float cost, bool custom = false) {
        gh::PartDef p;
        p.id = id;
        p.name = name;
        p.cost_min = cost * 0.3f;
        p.cost_max = cost;
        p.custom = custom;
        d.parts.push_back(p);
    };
    add(1, "Hood", 300);
    add(2, "Battery", 80);
    add(3, "Oil Filter", 12);
    add(4, "Engine Oil", 30);
    add(5, "Front Brake Pads", 60);
    add(6, "Racing Brake Pads", 400, true);  // an upgrade is never a service part
    CHECK(gh::service::of(*d.part(3)) == "oil" && gh::service::of(*d.part(4)) == "oil" && gh::service::of(*d.part(6)).empty());
    gh::PartDef shoes;
    shoes.name = "Front Brake Shoes";  // a semi's air drums
    CHECK(gh::service::of(shoes) == "brakes");
    CHECK(gh::service::offered(d) == (std::vector<std::string>{"oil", "brakes", "battery"}));
    gh::CommentBook book;
    float seq = 0;
    auto rnd = [&] { seq += 0.37f; return seq - std::floor(seq); };
    gh::JobTuning t{1, true, true, true, true};
    auto oil = gh::service::make(book, d, rnd, t, "oil");
    CHECK(oil && oil->start.size() == 2 && oil->id == gh::kRandomJobId);
    if (oil) {
        CHECK(gh::service::job_services(*oil) == std::vector<std::string>{"oil"});
        CHECK(oil->fee >= gh::kMinFee && oil->fee < 150 && oil->anxiety == 0);
        CHECK(oil->request().find("oil change") != std::string::npos);
        for (const auto& r : oil->start) CHECK(r.condition == 0 && r.subject != 6);
    }
    CHECK(!gh::service::make(book, d, rnd, t, "wipers"));  // no wiper blades on this model
    for (int i = 0; i < 40; ++i) {
        auto j = gh::service::make(book, d, rnd, t);
        CHECK(j && !gh::service::job_services(*j).empty() && j->start.size() <= 4);
    }
    gh::CarDef bare;
    bare.parts = {d.parts[0]};
    CHECK(gh::service::offered(bare).empty() && !gh::service::make(book, bare, rnd, t));
    CHECK(gh::service::chance(0) > gh::service::chance(4) && gh::service::chance(4) > 0);
}
