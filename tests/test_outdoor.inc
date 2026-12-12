#include "outdoor.h"
#include "outdoor_build.h"
#include "auction.h"

namespace {
bool has_node(const gh::Model& m, const std::string& n) {
    for (const auto& p : m.parts)
        if (p.node == n) return true;
    return false;
}
bool vertices_finite(const gh::Model& m) {
    for (const auto& v : m.vertices)
        for (float f : v.pos)
            if (!std::isfinite(f)) return false;
    return !m.vertices.empty();
}
}  // namespace

TEST(outdoor_light_follows_the_clock) {
    const gh::OutdoorLight noon = gh::outdoor_light(12), night = gh::outdoor_light(1), sunset = gh::outdoor_light(18.3f);
    CHECK(noon.lamps == 0 && night.lamps > 0.5f);         // lamps lit only in the dark
    CHECK(night.sun[0] < noon.sun[0] && night.stars > 0 && noon.stars == 0);
    CHECK(sunset.sun[0] > sunset.sun[2]);                 // an orange sunset
    for (float h = 0; h <= 24; h += 0.25f) {              // smooth and in range all day
        const gh::OutdoorLight a = gh::outdoor_light(h), b = gh::outdoor_light(h + 0.25f);
        for (int c = 0; c < 3; ++c) {
            CHECK(a.sun[c] >= 0 && a.sun[c] <= 1.5f);
            CHECK(std::fabs(a.sun[c] - b.sun[c]) < 0.25f);
        }
    }
    CHECK(gh::season_snow(1) > 0 && gh::season_snow(12) > 0 && gh::season_snow(7) == 0 && gh::season_snow(0) == 0);
}

TEST(outdoor_stage_dressing_and_calls) {
    gh::Model st = gh::make_stage_dressing({0, 22, -300}, 160, 120, 7, nullptr);
    CHECK(vertices_finite(st));
    for (const char* n : {"stage:banner", "stage:podium", "stage:placard", "stage:call:once", "stage:call:twice",
                          "stage:call:sold", "stage:call:nosale"})
        CHECK(has_node(st, n));
    for (const auto& p : st.parts) CHECK(p.texture < int(st.textures.size()));
    // one call at a time: every other call board hidden, none shown for 0
    CHECK(gh::stage_hidden_calls(0).size() == 4);
    for (int c = 1; c <= 4; ++c) {
        auto h = gh::stage_hidden_calls(c);
        CHECK(h.size() == 3);
        CHECK(std::find(h.begin(), h.end(), std::string("stage:call:") + gh::kStageCalls[c - 1]) == h.end());
    }
    CHECK(gh::stage_centre_z(0, 100) < gh::kStageFrontZ);  // the turntable's front stays on the stage
}

TEST(outdoor_bidders_and_paddles) {
    std::vector<gh::BidderSpot> spots;
    for (int k = 0; k < 7; ++k) spots.push_back({{float(k) * 60, 0, 0}, 0.3f * float(k), 0.7f});
    gh::Model m = gh::make_bidders(spots, 4, 12);
    CHECK(vertices_finite(m));
    CHECK(m.textures.size() == 4);  // a numbered paddle each for the four bidders
    CHECK(has_node(m, "bidder:4:up:paddle") && !has_node(m, "bidder:5:up:paddle") && has_node(m, "bidder:7:head"));
    for (const auto& p : m.parts) CHECK(p.texture < int(m.textures.size()));
    auto h = gh::bidders_hidden(4, {false, true, false, false});
    auto hidden = [&](const std::string& n) { return std::find(h.begin(), h.end(), n) != h.end(); };
    CHECK(hidden("bidder:1:up") && hidden("bidder:1:up:paddle") && !hidden("bidder:1:down"));
    CHECK(!hidden("bidder:2:up") && !hidden("bidder:2:up:paddle") && hidden("bidder:2:down"));
    CHECK(gh::bidders_hidden(4, {}).size() == 12);  // nobody bidding: every paddle down
    // the same lot number gives the same crowd
    gh::Model again = gh::make_bidders(spots, 4, 12);
    CHECK(again.vertices.size() == m.vertices.size());
}

TEST(outdoor_turntable_and_cinder_blocks) {
    gh::Model t = gh::make_turntable(150, gh::kTurntableHeight, nullptr);
    CHECK(vertices_finite(t) && !t.textures.empty());
    float top = -1e9f, reach = 0;
    for (const auto& v : t.vertices) {
        top = std::max(top, v.pos[1]);
        reach = std::max(reach, std::hypot(v.pos[0], v.pos[2]));
    }
    CHECK(top >= gh::kTurntableHeight && top < gh::kTurntableHeight + 2 && reach <= 151);  // brass strip on top
    // a car: body plus four wheels; one wheel off -> blocks under that corner only
    gh::Model car;
    auto add = [&](const std::string& node, float x, float z) {
        gh::DrawPart p;
        p.node = node;
        p.first = uint32_t(car.vertices.size());
        for (int i = 0; i < 8; ++i) {
            gh::Vertex v;
            v.pos[0] = x + ((i & 1) ? 12 : -12); v.pos[1] = (i & 2) ? 30 : 0; v.pos[2] = z + ((i & 4) ? 6 : -6);
            car.vertices.push_back(v);
        }
        p.count = 8;
        car.parts.push_back(p);
    };
    add("body", 0, 0);
    car.min = {-72, 0, -46};
    car.max = {72, 30, 46};
    add("^wheel_fl", -60, 40); add("^wheel_fr", 60, 40); add("^wheel_rl", -60, -40); add("^wheel_rr", 60, -40);
    CHECK(gh::make_cinder_blocks(car, {}).vertices.empty());
    gh::Model blocks = gh::make_cinder_blocks(car, {"^wheel_fl"});
    CHECK(vertices_finite(blocks));
    for (const auto& v : blocks.vertices) CHECK(v.pos[0] < 0 && v.pos[2] > 0);  // only under the front left
}

TEST(auction_sale_days) {
    CHECK(gh::roll_sale_day(0.5f, 0.1f) == gh::SaleDay::none);  // most visits are ordinary
    CHECK(gh::roll_sale_day(0.1f, 0.1f) == gh::SaleDay::trucks);
    CHECK(gh::roll_sale_day(0.1f, 0.5f) == gh::SaleDay::muscle);
    CHECK(gh::roll_sale_day(0.1f, 0.9f) == gh::SaleDay::barn);
    CHECK(gh::sale_day_fits(gh::SaleDay::trucks, "f150", "Ford F150") && !gh::sale_day_fits(gh::SaleDay::trucks, "Mustang", "1967 Ford Mustang"));
    CHECK(gh::sale_day_fits(gh::SaleDay::trucks, "my_truck", "2005 Chevrolet Silverado"));
    CHECK(gh::sale_day_fits(gh::SaleDay::muscle, "cammod", "CamMod") && gh::sale_day_fits(gh::SaleDay::muscle, "x", "2008 Dodge Challenger"));
    CHECK(!gh::sale_day_fits(gh::SaleDay::muscle, "escort", "Ford Escort"));
    CHECK(gh::sale_day_fits(gh::SaleDay::barn, "escort", "Ford Escort") && gh::sale_day_fits(gh::SaleDay::none, "escort", "Ford Escort"));
    CHECK(std::string(gh::sale_day_banner(gh::SaleDay::none)) == "AUCTION");
    for (gh::SaleDay d : {gh::SaleDay::none, gh::SaleDay::trucks, gh::SaleDay::muscle, gh::SaleDay::barn}) {
        const std::string b = gh::sale_day_banner(d);
        for (char c : b) CHECK(gh::outdoor::has_glyph(c));  // the banner can paint every letter
    }
}
