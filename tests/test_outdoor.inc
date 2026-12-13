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
    CHECK(gh::make_cinder_blocks(car, {}, car.min.y).vertices.empty());
    gh::Model blocks = gh::make_cinder_blocks(car, {"^wheel_fl"}, car.min.y);
    CHECK(vertices_finite(blocks));
    for (const auto& v : blocks.vertices) CHECK(v.pos[0] < 0 && v.pos[2] > 0);  // only under the front left
    // an unfitted big tire reaching lower does not lift the car; fitted, it does; stock wheels count even when off
    add("^bigwheel_fl", -60, 40);
    for (uint32_t i = car.parts.back().first; i < car.parts.back().first + 8; ++i) car.vertices[i].pos[1] -= 20;
    CHECK(gh::rest_height(car, {"^bigwheel_fl"}, {"^bigwheel_fl"}) == 0);
    CHECK(gh::rest_height(car, {"^wheel_fl"}, {"^bigwheel_fl"}) == -20);
    CHECK(gh::rest_height(car, {"^wheel_fl", "^bigwheel_fl"}, {"^bigwheel_fl"}) == 0);
}

TEST(auction_sale_days) {
    CHECK(gh::roll_sale_day(0.5f, 0.1f) == gh::SaleDay::none);  // most visits are ordinary
    CHECK(gh::roll_sale_day(0.1f, 0.1f) == gh::SaleDay::trucks);
    CHECK(gh::roll_sale_day(0.1f, 0.5f) == gh::SaleDay::muscle);
    CHECK(gh::roll_sale_day(0.1f, 0.9f) == gh::SaleDay::barn);
    CHECK(gh::roll_sale_day(0.1f, 0.7f) == gh::SaleDay::bikes);
    CHECK(gh::sale_day_fits(gh::SaleDay::bikes, "honda_cb750", "1970 Honda CB750 Four", true));
    CHECK(!gh::sale_day_fits(gh::SaleDay::bikes, "Mustang", "1967 Ford Mustang"));
    CHECK(!gh::sale_day_fits(gh::SaleDay::trucks, "x", "Ural Gear-Up pickup", true));  // theme days for cars take no bikes
    CHECK(gh::sale_day_fits(gh::SaleDay::barn, "honda_cb750", "1970 Honda CB750 Four", true));
    CHECK(std::string(gh::sale_day_banner(gh::SaleDay::bikes)) == "BIKE DAY");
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

#include "buyers.h"

TEST(buyers_offers_are_a_gamble) {
    // odds 35 / 40 / 20 / 5 and the price ranges Fett set
    int n[4] = {0, 0, 0, 0};
    for (int i = 0; i < 1000; ++i) ++n[int(gh::roll_buyer_kind((float(i) + 0.5f) / 1000))];
    CHECK(n[0] == 350 && n[1] == 400 && n[2] == 200 && n[3] == 50);
    auto near = [](float a, float b) { return std::fabs(a - b) < 1e-4f; };
    CHECK(near(gh::buyer_factor(gh::BuyerKind::lowball, 0), 0.30f) && near(gh::buyer_factor(gh::BuyerKind::lowball, 1), 0.65f));
    CHECK(near(gh::buyer_factor(gh::BuyerKind::fair, 0), 0.80f) && near(gh::buyer_factor(gh::BuyerKind::fair, 1), 1.10f));
    CHECK(near(gh::buyer_factor(gh::BuyerKind::generous, 0), 1.20f) && near(gh::buyer_factor(gh::BuyerKind::generous, 1), 1.60f));
    CHECK(gh::buyer_factor(gh::BuyerKind::bonehead, 1) <= 2.0f + 1e-4f && gh::buyer_factor(gh::BuyerKind::bonehead, 0) > 1.5f);
    // rare: never two jobs running, then about one calm moment in eight
    CHECK(!gh::buyer_comes(0, 0) && !gh::buyer_comes(1, 0) && gh::buyer_comes(2, 0.1f) && !gh::buyer_comes(5, 0.2f));
}

TEST(buyers_changes_and_saves) {
    gh::CarDef d;
    gh::AssetPack p;
    std::string err;
    CHECK(p.open(assets_dir()) && gh::load_cardef(p, "Mustang", d, err));
    gh::Auto car(d);
    car.fill_stock(2);  // every part a bit worn: a fix-up can be asked for
    gh::OwnedCar c;
    c.career_num = 7;
    c.worn = 1;
    const float est = gh::auction_estimate(car, c.worn);
    CHECK(est > 0);
    // a straight fair offer: within 80-110% (rounded to $5)
    gh::BuyerOffer o = gh::make_buyer_offer_with(car, c, 0.5f, 0.5f, 0.9f, 0, 0);
    CHECK(o.kind == gh::BuyerKind::fair && o.change == gh::BuyerChange::none && o.car_num == 7);
    CHECK(o.amount >= est * 0.8f - 5 && o.amount <= est * 1.1f + 5 && o.as_is == o.amount);
    // a change: pays more for the car as it will be, less as it is
    gh::BuyerOffer ch = gh::make_buyer_offer_with(car, c, 0.5f, 0.5f, 0.1f, 0, 0);
    CHECK(ch.change == gh::BuyerChange::fix_part && ch.part >= 0);
    CHECK(ch.amount > ch.as_is);
    CHECK(!gh::buyer_change_done(ch, car, c.worn));
    gh::Auto fixed(d);
    fixed.fill_stock(2);
    std::vector<gh::FittedPart> parts = fixed.fitted();
    for (auto& f : parts) if (f.id == ch.part) f.condition = 3;
    fixed.set_fitted(parts);
    CHECK(gh::buyer_change_done(ch, fixed, c.worn));
    gh::BuyerOffer paint = gh::make_buyer_offer_with(car, c, 0.5f, 0.5f, 0.1f, 0.999f, 0);  // the last ask: fresh paint
    CHECK(paint.change == gh::BuyerChange::fresh_paint && !gh::buyer_change_done(paint, car, 1) && gh::buyer_change_done(paint, car, 0));
    // the words name the car, the price and the change
    const std::string t = gh::buyer_text(ch, "1967 Ford Mustang", "Carb");
    CHECK(t.find("1967 Ford Mustang") != std::string::npos && t.find("Carb") != std::string::npos &&
          t.find("$" + std::to_string(int(std::lround(ch.amount)))) != std::string::npos);
    CHECK(std::string(gh::buyer_work(ch)) != "None" && std::string(gh::buyer_work(paint)) == "Easy");
    {  // every change offer fits the card's box in the big letters: the longest words, a long car and part name
        gh::BuyerOffer lng = ch;
        for (int k = 0; k < 4; ++k)
            for (int w = 0; w < 3; ++w) {
                lng.kind = gh::BuyerKind(k);
                lng.words = w;
                lng.amount = 12345;
                const size_t n = gh::buyer_text(lng, "1970 Plymouth Road Runner", "Front Right Wheel").size() + 14;
                CHECK(n <= 175);
            }
    }
    // a deal survives the save
    gh::BuyerOffer back = gh::BuyerOffer::from_json(ch.to_json());
    CHECK(back.kind == ch.kind && back.change == ch.change && back.part == ch.part && back.car_num == 7 &&
          std::fabs(back.amount - ch.amount) < 0.01f);
    CHECK(gh::BuyerOffer::from_json(nlohmann::json("junk")).car_num == 0);
    gh::Mechanic m;
    m.jobs_since_buyer = 3;
    m.buyer_deal = ch.to_json();
    gh::OwnedCar oc;
    oc.for_sale = true;
    m.cars.push_back(oc);
    auto m2 = gh::Mechanic::from_json(m.to_json());
    CHECK(m2 && m2->jobs_since_buyer == 3 && m2->buyer_deal.is_object() && !m2->cars.empty() && m2->cars[0].for_sale);
}

TEST(auction_hall_seats) {
    const gh::Model m = gh::make_hall_chairs(int(gh::kHallChairs.size()));
    CHECK(!m.parts.empty());
    for (const auto& p : m.parts) CHECK(p.node.rfind("hallchair:", 0) == 0);
    for (int k : gh::kHallChairOrder) CHECK(k >= 0 && k < int(gh::kHallChairs.size()));
    for (size_t k = 0; k < gh::kAuctionChairs.size(); ++k) {  // the crowd sits in the first four
        CHECK(gh::kHallChairs[k].x == gh::kAuctionChairs[k].x && gh::kHallChairs[k].top == gh::kAuctionChairs[k].top);
    }
    const gh::Image fl = gh::hall_floor_image(1);
    CHECK(fl.width == int(gh::kHallFloorX1 - gh::kHallFloorX0) && fl.height == int(470 - gh::kHallFloorTop));
}

TEST(lot_lamps_fit_the_renderer) {
    const gh::Scene none{};
    const auto lamps = gh::lot_lamps(none);
    CHECK(lamps.size() == 8);  // the renderer takes at most 8 (the far fence post made it 8)
}

TEST(lot_window_price_cards) {
    CHECK(gh::asking_price(4812) == 4800);
    CHECK(gh::asking_price(4826) == 4850);
    CHECK(gh::asking_price(3) == 50);
    gh::CarDef def;
    const gh::Model none{};
    CHECK(gh::make_window_cards(none, def, {}, 1000).parts.empty());  // no glass, no cards
}

TEST(lot_dust_builds_up) {
    CHECK(gh::lot_dust(0) == 0 && gh::lot_dust(3) == 0);
    CHECK(gh::lot_dust(8) > 0 && gh::lot_dust(8) < gh::lot_dust(12));
    CHECK(gh::lot_dust(99) == 0.5f);
    gh::Mechanic m;
    gh::OwnedCar c;
    c.parked = 7;
    m.cars.push_back(c);
    const auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->cars.size() == 1 && back->cars[0].parked == 7);
}

TEST(lot_list_rows) {
    // the card sits inside the screen, a row maps back to its lot index (scroll counted), outside closes
    for (int n : {1, 3, 8, 10, 14}) {
        const SDL_FRect c = gh::lot_list_card(n);
        CHECK(c.x >= 0 && c.y >= 0 && c.x + c.w <= 640 && c.y + c.h <= 452);  // clear of the buttons under the view
        for (int i = 0; i < std::min(n, gh::kLotListRows); ++i) {
            const SDL_FRect r = gh::lot_list_row(n, i);
            CHECK(gh::lot_list_at(n, 0, r.x + 5, r.y + r.h / 2) == i);
            CHECK(gh::lot_list_at(n, gh::lot_list_max_scroll(n), r.x + 5, r.y + r.h / 2) == i + gh::lot_list_max_scroll(n));
        }
        CHECK(gh::lot_list_at(n, 0, c.x - 1, c.y + 10) == -2);
        CHECK(gh::lot_list_at(n, 0, c.x + 20, c.y + 4) == -1);  // the heading
    }
    CHECK(gh::lot_list_max_scroll(14) == 4 && gh::lot_list_max_scroll(8) == 0);
    CHECK(std::string(gh::lot_list_status(2)) == "Buyer Waiting" && std::string(gh::lot_list_status(0)).empty());
}

TEST(lot_weather_days) {
    // about one day in five, the same answer all day, and an overcast light that is greyer and dimmer
    int gray = 0;
    for (int d = 0; d < 365 * 3; ++d) gray += gh::weather_day(2026 + d / 365, 1 + (d / 31) % 12, 1 + d % 28) ? 1 : 0;
    CHECK(gray > 365 * 3 / 8 && gray < 365 * 3 / 3);
    CHECK(gh::weather_day(2026, 12, 13) == gh::weather_day(2026, 12, 13));
    const gh::OutdoorLight sun = gh::outdoor_light(18.3f), oc = gh::overcast(sun);
    CHECK(oc.gray == 1 && oc.stars == 0);
    CHECK(oc.sun[0] + oc.sun[1] + oc.sun[2] < sun.sun[0] + sun.sun[1] + sun.sun[2]);
    CHECK(std::fabs(oc.sun[0] - oc.sun[2]) < std::fabs(sun.sun[0] - sun.sun[2]));  // the orange sunset goes flat
}

TEST(lot_second_row) {
    // L9: blocks of four for $5,000 / $10,000 / $15,000, saved with the mechanic; the second row faces the first
    CHECK(gh::lot_space_price(0) == 5000 && gh::lot_space_price(4) == 10000 && gh::lot_space_price(8) == 15000);
    CHECK(gh::lot_space_price(12) == 0);
    gh::Mechanic m;
    CHECK(m.lot_size(true) == 12);
    m.lot_spaces = 8;
    CHECK(m.lot_size(true) == 20 && m.lot_size(false) == 12);  // Original: the lot as it was
    m.name = "Fett";
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->lot_spaces == 8);
    gh::AssetPack p;
    if (!p.open(assets_dir())) return;
    gh::Scene s; std::string err;
    if (!gh::load_scene(p, "carlot", s, err)) return;
    const auto slots = s.car_slots();
    CHECK(slots.size() == 12);
    for (int j = 0; j < gh::kLotRow2Spaces; ++j) {
        const gh::Vec3 c = gh::lot_row2_centre(s, j);
        CHECK(std::fabs(c.z - slots[size_t(11 - j)]->center.z) < 0.01f);  // across from space 12 - j
        CHECK(c.x < slots[0]->center.x - 600);  // a lane between the rows
    }
    CHECK(gh::lot_carports(s, 0).size() == 1 && gh::lot_carports(s, 4).size() == 2 && gh::lot_carports(s, 12).size() == 3);
    CHECK(gh::make_lot_row2_paint(s, 0).vertices.empty() && !gh::make_lot_row2_paint(s, 4).vertices.empty());
    gh::Renderer3D::Env env;
    gh::add_lot_roof_shade(env, s, 12);
    CHECK(env.shadows.size() == 3);
    for (const auto& sh : env.shadows) CHECK(sh.strength < 0);  // roofs: keep snow and rain off the ground under them
    {  // a tall vehicle (a semi, an RV) under a carport: that carport is left out, an ordinary car keeps it
        const auto ports = gh::lot_carports(s, 12);
        const float cx = (ports[1].xl + ports[1].xb) * 0.5f, cz = (ports[1].z0 + ports[1].z1) * 0.5f;
        const std::pair<gh::Vec3, gh::Vec3> car{{cx - 200, -12, cz - 80}, {cx + 200, 100, cz + 80}};
        const std::pair<gh::Vec3, gh::Vec3> rig{{cx - 300, -12, cz - 100}, {cx + 300, 320, cz + 100}};
        CHECK(gh::lot_carport_blocked(s, 12, {car}) == 0);
        CHECK(gh::lot_carport_blocked(s, 12, {car, rig}) == 2);
        gh::Renderer3D::Env e2;
        gh::add_lot_roof_shade(e2, s, 12, 2);
        CHECK(e2.shadows.size() == 2);
    }
    const gh::Model d = gh::make_lot_dressing(s, "Fett", 1, 12);
    int ports = 0;
    for (const auto& part : d.parts) ports += part.node.find(":sheet") != std::string::npos ? 1 : 0;
    CHECK(ports == 3);
}

#include "people.h"

TEST(people_recipes_round_trip_and_keep_other_keys) {
    const nlohmann::json j = nlohmann::json::parse(R"({"id":"x1","sex":"f","build":"heavy","age":"teen","skin":4,"hair":"bun",
        "hair_colour":"#112233","hat":"knit","top":"vest","top_colour":"#aa0000","glasses":"shades","beard":"none",
        "earrings":"pearl","name":"Dot","roles":["granny"],"kind":"story","portrait":{"nose":"bulb"}})");
    const gh::PersonLook p = gh::person_look_from_json(j);
    CHECK(p.woman && p.build == 2 && p.age == 0 && p.teen && p.skin == 4 && p.hair == "bun" && p.hat == "beanie");
    CHECK(p.hair_colour == 0x112233 && p.top_colour == 0xaa0000 && p.glasses == "shades" && p.earrings == "pearl");
    const nlohmann::json back = gh::person_look_to_json(p);
    CHECK(back["name"] == "Dot" && back["roles"][0] == "granny" && back["kind"] == "story" && back["age"] == "teen");
    CHECK(back["portrait"]["nose"] == "bulb" && back["hair_colour"] == "#112233");
    CHECK(gh::person_look_from_json(nlohmann::json::parse(R"({"age":"senior"})")).age == 2);
    CHECK(gh::people_from_json(nlohmann::json::parse(R"([{"id":"a"},{"no_id":1},3])")).size() == 1);
    CHECK(gh::people_from_json(nlohmann::json::parse("{}")).empty());
    // the same seed always makes the same person, and the 48 regulars are not all alike
    CHECK(gh::person_look_to_json(gh::person_look(7)) == gh::person_look_to_json(gh::person_look(7)));
    std::set<std::string> kinds;
    for (uint32_t s = 1; s <= 48; ++s) kinds.insert(gh::person_look_to_json(gh::person_look(s)).dump());
    CHECK(kinds.size() == 48);
}

TEST(people_build_every_look_with_all_nodes) {
    const char* hats[] = {"none", "cap", "cowboy", "flatcap", "beanie", "sunhat", "police", "bandana", "ranger", "balaclava", "hardhat"};
    const char* hairs[] = {"bald", "short", "long", "ponytail", "bun", "curly", "slick", "spiky", "bob", "combover", "mohawk"};
    const char* tops[] = {"tshirt", "flannel", "workjacket", "overalls", "blazer", "hoodie", "blouse", "vest", "suit", "uniform", "coverall", "racing"};
    const char* beards[] = {"none", "stubble", "full", "moustache", "handlebar", "goatee"};
    for (int k = 0; k < 12; ++k) {
        gh::PersonLook p;
        p.woman = k % 2; p.build = k % 3; p.age = (k / 3) % 3; p.teen = k == 5;
        p.hat = hats[k % 11]; p.hair = hairs[(k * 5) % 11]; p.top = tops[k]; p.beard = beards[k % 6];
        p.glasses = k % 3 == 0 ? "round" : k % 3 == 1 ? "shades" : "none"; p.earrings = k % 4 == 0 ? "gold" : "none";
        gh::PersonProps props;
        props.paddle = k % 2 ? 123 : 0;
        props.gavel = k % 2 == 0;
        const gh::Model m = gh::make_person(p, "p", props);
        CHECK(vertices_finite(m));
        for (const char* n : {"p:pelvis", "p:spine", "p:head", "p:arm_l", "p:arm_r", "p:fore_l", "p:fore_r", "p:thigh_l", "p:thigh_r", "p:shin_l", "p:shin_r"})
            CHECK(has_node(m, n));
        CHECK(has_node(m, "p:paddle") == (props.paddle > 0) && has_node(m, "p:gavel") == props.gavel);
        for (const auto& part : m.parts) CHECK(part.texture < int(m.textures.size()));
        const float h = gh::person_height(p);
        CHECK(m.max.y > h - 3 && m.max.y < h + 20 && m.min.y > -1 && m.min.y < 4);  // feet on the floor, hats on top
        std::map<std::string, gh::Mat4> xf;
        gh::person_pose_nodes(p, "p", gh::pose_walking(0.3f), xf);
        for (const auto& part : m.parts) CHECK(xf.count(part.node) == 1);  // every part moves with a bone
    }
}

TEST(people_poses_sit_raise_and_point) {
    const gh::PersonLook p = gh::person_look(3);
    std::map<std::string, gh::Mat4> xf;
    // seated: the hips sit just above the seat
    gh::person_pose_nodes(p, "p", gh::pose_seated(p, 44), xf);
    const float hip = 0.525f * gh::person_height(p);
    CHECK(std::fabs(xf["p:pelvis"].point({0, hip, 0}).y - 53) < 1);
    // a paddle goes up: the hand climbs above the head, then comes down again
    const float hand = 0.818f * gh::person_height(p) - 2 - 0.332f * gh::person_height(p);
    auto hand_y = [&](float raise) {
        std::map<std::string, gh::Mat4> m;
        gh::person_pose_nodes(p, "p", gh::crowd_pose(p, 44, 1, 3, raise, 0), m);
        return m["p:fore_r"].point({0.2f * 20, hand, 0}).y;
    };
    CHECK(hand_y(gh::kPaddleUp * 0.5f) > hand_y(0) + 50);
    CHECK(std::fabs(hand_y(0.001f) - hand_y(0)) < 5);
    // walking keeps the feet on the floor (within a little) through the stride
    for (float ph = 0; ph < 1; ph += 0.1f) {
        std::map<std::string, gh::Mat4> m;
        gh::person_pose_nodes(p, "p", gh::pose_walking(ph, gh::person_height(p)), m);
        const float l = m["p:shin_l"].point({0, 2, 0}).y, r = m["p:shin_r"].point({0, 2, 0}).y;
        CHECK(std::min(l, r) < 4.5f && std::min(l, r) > -1.5f);
    }
    // the staff: a bid to the left gets pointed at, and the gavel comes down on SOLD
    gh::AuctionStaff st;
    st.tick(1);
    const gh::PersonPose idle = st.ring_pose();
    st.bid(0.8f, 0.8f);
    st.tick(0.5f);
    CHECK(st.ring_pose().arm_out[0] > idle.arm_out[0] + 1);
    CHECK(st.ring_pose().head_yaw > 0.3f);
    st.call(gh::AuctionStaff::Call::twice);
    for (int i = 0; i < 40; ++i) st.tick(0.05f);
    CHECK(st.gavel_up > 0.9f && st.podium_pose().arm_fwd[1] > 1.0f);
    st.sold();
    for (int i = 0; i < 10; ++i) st.tick(0.05f);
    CHECK(st.gavel_up < 0.2f);
    for (int i = 0; i < 100; ++i) st.tick(0.05f);
    const gh::PersonPose calm = st.podium_pose();
    CHECK(calm.arm_fwd[1] < 1.0f);
}

#include "lotpeople.h"

TEST(lot_people_buyer_and_browser) {
    // L4: a recipe for every customer picture, the buyer beside the car facing it, the browser never inside the car
    gh::AssetPack p;
    if (p.open(assets_dir()) && p.exists("people/customers.json")) {
        auto j = p.load_json("people/customers.json");
        CHECK(j.has_value());
        const auto people = j ? gh::people_from_json(*j) : std::vector<gh::PersonLook>{};
        CHECK(people.size() >= 30);
        for (const auto& c : people) {
            CHECK(c.id.rfind("customer_", 0) == 0);
            const std::string name = c.id.substr(9);
            CHECK(p.exists("jobs/random/" + name + "-h.jpg"));
            CHECK(gh::customer_for_face(people, "jobs/random/" + name + "-s.jpg") == &c);
        }
        CHECK(gh::customer_for_face(people, "jobs/random/BIKER-h.jpg") != nullptr);
        CHECK(gh::customer_for_face(people, "jobs/random/nobody-h.jpg") == nullptr);
    }
    const gh::LotFootprint car = gh::lot_footprint({-200, 0, -80}, {200, 100, 80}, gh::translate({500, -12, 1000}));
    CHECK(std::fabs(car.center.x - 500) < 0.01f && std::fabs(car.half_x - 200) < 0.01f && std::fabs(car.half_z - 80) < 0.01f);
    float yaw = 0;
    const gh::Vec3 at = gh::lot_buyer_spot(car, {900, 200, 1600}, yaw);
    CHECK(at.z > car.center.z + car.half_z);  // on the side the camera sees
    const gh::Vec3 fwd{-std::sin(yaw), 0, -std::cos(yaw)};  // person_place: facing -z turned by yaw
    CHECK(fwd.z < -0.5f);  // facing the car
    const gh::PersonLook look = gh::person_look(5);
    bool walked = false, stopped = false;
    for (float t = 0; t < 60; t += 0.25f) {
        const gh::LotWalk w = gh::lot_browser_walk(car, look, t, 77);
        const bool inside = std::fabs(w.at.x - car.center.x) < car.half_x + 20 && std::fabs(w.at.z - car.center.z) < car.half_z + 20;
        CHECK(!inside);
        walked |= w.walking;
        stopped |= !w.walking;
    }
    CHECK(walked && stopped);
}

TEST(lot_background_reaches_the_horizon) {
    // fields all round the lot out past a far-off tree line, so the lot no longer ends in sky
    gh::AssetPack p;
    if (!p.open(assets_dir())) return;
    gh::Scene s; std::string err;
    if (!gh::load_scene(p, "carlot", s, err)) return;
    const gh::Model far = gh::make_lot_surroundings(s);
    CHECK(!far.vertices.empty());
    CHECK(far.min.x < -10000 && far.max.x > 10000 && far.min.z < -10000 && far.max.z > 10000);
    for (int month : {6, 10, 1}) {
        const gh::Model d = gh::make_lot_dressing(s, "Fett", month);
        const gh::DrawPart* band = nullptr;
        for (const auto& part : d.parts) if (part.node == "lot:far:backdrop") band = &part;
        CHECK(band != nullptr);
        if (!band || band->texture < 0) continue;
        const gh::Image& im = d.textures[size_t(band->texture)];
        auto alpha = [&](int x, int y) { return im.rgba[(size_t(y) * size_t(im.width) + size_t(x)) * 4 + 3]; };
        CHECK(alpha(10, 0) == 0);                 // open sky above the trees
        CHECK(alpha(10, im.height - 1) == 255);   // fields along the bottom, down to the ground
    }
}
