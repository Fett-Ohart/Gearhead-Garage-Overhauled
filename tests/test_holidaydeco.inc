// Holiday dressing of the places (src/holidaydeco.h): every holiday puts props on every kind of spot, the car lot and
// the Workshop bay take them under their own node groups, and no holiday means no props.

#include "bay.h"
#include "holidaydeco.h"
#include "outdoor.h"

TEST(holidaydeco_every_holiday_dresses_every_spot_kind) {
    using gh::holidaydeco::Spot;
    using gh::holidaydeco::SpotKind;
    const std::vector<SpotKind> kinds = {SpotKind::fence, SpotKind::door, SpotKind::sign, SpotKind::post, SpotKind::ground,
                                         SpotKind::wall_in, SpotKind::window, SpotKind::roof_edge, SpotKind::stack,
                                         SpotKind::canopy_edge, SpotKind::crane, SpotKind::table, SpotKind::bunting};
    CHECK((gh::holidaydeco::holidays().size()) == (size_t(11)));
    for (const auto& h : gh::holidaydeco::holidays()) {
        for (SpotKind k : kinds) {
            gh::outdoor::Builder b;
            std::vector<gh::Image> tex;
            const int n = gh::holidaydeco::add(b, tex, "test", h, {Spot{k, {0, 0, 0}, {0, 0, -1}, 200}});
            CHECK(n > 0);
            size_t verts = 0;
            for (const auto& p : b.pieces) {
                verts += p.v.size();
                CHECK(p.part.node.rfind("test:holiday:", 0) == 0);
                CHECK(p.part.texture < int(tex.size()));
            }
            CHECK(verts > 0);
        }
        const auto cols = gh::holidaydeco::bulb_colors(h);
        CHECK(cols[0].x + cols[0].y + cols[0].z > 0.3f);
    }
    gh::outdoor::Builder b;
    std::vector<gh::Image> tex;
    const std::vector<Spot> one = {Spot{SpotKind::ground, {0, 0, 0}, {0, 0, -1}, 200}};
    CHECK(gh::holidaydeco::add(b, tex, "test", "", one) == 0);
    CHECK(gh::holidaydeco::add(b, tex, "test", "arborday", one) == 0);
    CHECK(b.pieces.empty());
    for (const auto& name : gh::holidaydeco::cutout_names()) {
        const gh::Image im = gh::holidaydeco::cutout_image(name);
        int solid = 0, clear = 0;
        for (size_t i = 3; i < im.rgba.size(); i += 4) (im.rgba[i] > 128 ? solid : clear)++;
        CHECK(solid > 200);  // a shape, with clear room round it
        CHECK(clear > 200);
    }
}

TEST(holidaydeco_scale_grows_props_about_their_spot) {
    using gh::holidaydeco::Spot;
    using gh::holidaydeco::SpotKind;
    auto span = [](float scale) {
        gh::outdoor::Builder b;
        std::vector<gh::Image> tex;
        Spot s{SpotKind::ground, {500, 0, 500}, {0, 0, -1}, 200, scale};
        gh::holidaydeco::add(b, tex, "t", "halloween", {s});
        float top = 0;
        for (const auto& p : b.pieces)
            for (const auto& v : p.v) top = std::max(top, v.pos[1]);
        return top;
    };
    CHECK(span(1.6f) > span(1.0f) * 1.5f);
}

TEST(holidaydeco_bay_takes_holiday_props_per_wall) {
    const gh::Vec3 lo{-200, 0, -80}, hi{200, 120, 80};
    const gh::Model plain = gh::make_bay(lo, hi, 0);
    for (const auto& p : plain.parts) CHECK(p.node.find(":holiday:") == std::string::npos);
    for (const char* h : {"christmas", "halloween", "july4"}) {
        const gh::Model m = gh::make_bay(lo, hi, 0, {}, nullptr, h);
        std::set<std::string> walls;
        for (const auto& p : m.parts) {
            const auto at = p.node.find(":holiday:");
            if (at != std::string::npos) walls.insert(p.node.substr(0, at));
        }
        CHECK(walls.count("bay:back") && walls.count("bay:left") && walls.count("bay:right") && walls.count("bay:front"));
        // the camera inside the room near the back wall leaves the back wall's holiday props out with it
        std::vector<std::string> hidden;
        gh::bay_hidden(m, {m.max.x - 5, 60, 0}, hidden);
        bool back_hidden = false;
        for (const auto& n : hidden) back_hidden |= n.rfind("bay:back:holiday:", 0) == 0;
        CHECK(back_hidden);
    }
}

TEST(holidaydeco_lot_spots_cover_fence_garage_and_sign) {
    std::set<gh::holidaydeco::SpotKind> kinds;
    for (const auto& s : gh::lot_holiday_spots()) kinds.insert(s.kind);
    using K = gh::holidaydeco::SpotKind;
    for (K k : {K::fence, K::post, K::door, K::window, K::sign, K::roof_edge, K::ground, K::banner, K::bunting}) CHECK(kinds.count(k));
}

TEST(holidaydeco_wall_calendar_marks_the_holidays) {
    using gh::holidaydeco::holiday_on;
    CHECK(holiday_on(2026, 12, 25) == "christmas");
    CHECK(holiday_on(2026, 4, 5) == "easter");        // Easter Sunday 2026
    CHECK(holiday_on(2027, 3, 28) == "easter");
    CHECK(holiday_on(2026, 11, 26) == "thanksgiving");  // 4th Thursday
    CHECK(holiday_on(2026, 5, 10) == "mothersday");
    CHECK(holiday_on(2026, 6, 21) == "fathersday");
    CHECK(holiday_on(2026, 2, 2) == "groundhog");
    CHECK(holiday_on(2026, 6, 25).empty());
    // every holiday's date falls inside the days talk::When counts as that holiday
    for (int m = 1; m <= 12; ++m)
        for (int d = 1; d <= 31; ++d) {
            const std::string h = holiday_on(2026, m, d);
            if (h.empty()) continue;
            gh::talk::When w;
            w.year = 2026; w.month = m; w.day = d;
            CHECK(w.holiday() == h);
        }
    const gh::Image plain = gh::holidaydeco::calendar_image(2026, 12, 14, false);
    const gh::Image marked = gh::holidaydeco::calendar_image(2026, 12, 14, true);
    CHECK(plain.width == 256 && plain.height == 336);
    CHECK(plain.rgba != marked.rgba);
    const gh::Model bay = gh::make_bay({-200, 0, -80}, {200, 120, 80}, 0, {}, nullptr, "", &plain);
    bool has = false;
    for (const auto& p : bay.parts) has |= p.node == "bay:right:calendar";
    CHECK(has);
}
