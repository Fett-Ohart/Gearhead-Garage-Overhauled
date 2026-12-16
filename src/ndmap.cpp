#include "ndmap.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>

namespace gh::nd {

namespace {

constexpr float kM = 0.53375f;  // the approved mockup (1600x900) to design units
SDL_FPoint mk(float x, float y) { return {x * kM, y * kM}; }

const SDL_Color kRoad{226, 172, 92, 255}, kRoadEdge{176, 120, 52, 255}, kRiver{150, 196, 230, 255}, kTree{120, 176, 110, 255},
    kTreeEdge{84, 136, 78, 255}, kField{204, 222, 176, 255}, kPencil{120, 118, 112, 200}, kMapInk{36, 30, 24, 255};

struct Spot { const char* id; float x, y; float tx, ty; };  // the picture's center; where its paper tag goes
const Spot kSpots[] = {
    {"workshop", 151, 267, 62, 402},  {"catalog", 173, 123, 215, 66},   {"carlot", 352, 179, 398, 86},
    {"truckyard", 550, 120, 590, 178}, {"junkyard", 325, 382, 196, 350}, {"auction", 596, 312, 648, 232},
    {"storeroom", 685, 384, 540, 400},
    // your other shops across town (shop growth X1/L*): the first, second and third extra shop
    {"shop0", 748, 300, 690, 300}, {"shop1", 505, 392, 420, 300}, {"shop2", 560, 222, 470, 250},
};

const Spot* spot(const std::string& id) {
    for (const auto& s : kSpots) if (id == s.id) return &s;
    return nullptr;
}

std::vector<SDL_FPoint> pts(std::initializer_list<SDL_FPoint> l) {
    std::vector<SDL_FPoint> v;
    for (auto p : l) v.push_back(mk(p.x, p.y));
    return v;
}

void road(Kit& k, const std::vector<SDL_FPoint>& p) {
    k.polyline(p, 6.5f, kRoadEdge);
    k.polyline(p, 4.6f, kRoad);
}

// The places' little pictures, centered on (x, y); pencil = a sketch of a place not open yet.
void picture(Kit& k, const std::string& id, float x, float y, bool pencil) {
    const SDL_Color ink = pencil ? kPencil : kMapInk;
    auto box = [&](SDL_FRect r, SDL_Color c) {
        if (!pencil) k.fill(r, c);
        k.frame(r, ink, pencil ? 0.8f : 1.1f);
    };
    if (id == "workshop") {
        box({x - 26, y - 4, 52, 30}, {236, 226, 206, 255});
        if (!pencil) k.poly({{x - 31, y - 3}, {x, y - 23}, {x + 31, y - 3}}, {196, 64, 48, 255});
        k.polyline({{x - 31, y - 3}, {x, y - 23}, {x + 31, y - 3}}, 1.1f, ink);
        box({x - 13, y + 6, 26, 20}, {110, 110, 116, 255});
    } else if (id == "catalog") {
        k.fill({x - 3, y, 6, 22}, ink);
        if (!pencil) k.round_fill({x - 18, y - 18, 36, 20}, 5, {60, 96, 190, 255}, {40, 70, 160, 255});
        k.round_frame({x - 18, y - 18, 36, 20}, 5, ink, 1);
        k.text(Face::plate, 6, x, y - 12, "MAIL", kWhite, Align::center);
    } else if (id == "carlot") {
        const SDL_Color cs[4] = {{232, 120, 40, 255}, {50, 100, 200, 255}, {70, 170, 80, 255}, {250, 246, 236, 255}};
        for (int i = 0; i < 4; ++i) {
            const SDL_FRect r{x - 31 + i * 16.5f, y - 12, 13, 25};
            box(r, {250, 246, 236, 255});
            if (!pencil && i < 3) k.round_fill({r.x + 2.5f, r.y + 6, r.w - 5, r.h - 12}, 1.5f, cs[i]);
        }
    } else if (id == "truckyard") {
        const SDL_Color cs[3] = {{190, 40, 40, 255}, {40, 90, 190, 255}, {50, 140, 70, 255}};
        for (int i = 0; i < 3; ++i) {
            box({x - 38, y - 12 + i * 8.5f, 62, 5}, {236, 236, 236, 255});
            box({x + 26, y - 12 + i * 8.5f, 12, 5}, cs[i]);
        }
    } else if (id == "junkyard") {
        for (int i = 0; i < 3; ++i) {
            const float bx = x - 30 + i * 21;
            if (!pencil) k.poly({{bx, y + 9}, {bx + 6, y - 7}, {bx + 20, y - 7}, {bx + 16, y + 9}}, {130, 92, 60, 255});
            k.polyline({{bx, y + 9}, {bx + 6, y - 7}, {bx + 20, y - 7}, {bx + 16, y + 9}}, 0.9f, ink);
        }
        k.line(x - 38, y + 10, x + 38, y + 10, 1.1f, ink);
    } else if (id == "auction") {
        box({x - 30, y - 2, 60, 28}, {214, 180, 120, 255});
        if (!pencil) k.poly({{x - 35, y - 1}, {x, y - 16}, {x + 35, y - 1}}, {150, 40, 36, 255});
        k.polyline({{x - 35, y - 1}, {x, y - 16}, {x + 35, y - 1}}, 1.1f, ink);
    } else if (id.rfind("shop", 0) == 0) {  // one of your other shops: a garage with a blue roof and a sign
        box({x - 22, y - 2, 44, 26}, {236, 226, 206, 255});
        if (!pencil) k.poly({{x - 27, y - 1}, {x, y - 18}, {x + 27, y - 1}}, {52, 90, 170, 255});
        k.polyline({{x - 27, y - 1}, {x, y - 18}, {x + 27, y - 1}}, 1.1f, ink);
        box({x - 10, y + 7, 20, 17}, {110, 110, 116, 255});
        if (!pencil) k.fill({x - 14, y - 9, 28, 6}, kGold);
    } else if (id == "storeroom") {  // a shed: the front and its side in perspective
        box({x - 22, y - 14, 30, 28}, {226, 214, 190, 255});
        k.polyline({{x + 8, y - 14}, {x + 22, y - 20}, {x + 22, y + 8}, {x + 8, y + 14}}, pencil ? 0.8f : 1.1f, ink);
        k.line(x - 14, y + 14, x - 14, y - 4, pencil ? 0.8f : 1.0f, ink);
        k.line(x, y + 14, x, y - 4, pencil ? 0.8f : 1.0f, ink);
        k.line(x - 14, y - 4, x, y - 4, pencil ? 0.8f : 1.0f, ink);
    }
}

void compass(Kit& k, float cx, float cy) {
    k.text(Face::plate, 7, cx, cy - 37, "N", kMapInk, Align::center);
    k.disc(cx, cy, 24, {250, 244, 228, 255});
    k.ring(cx, cy, 24, 1.4f, kMapInk);
    k.poly({{cx, cy - 21}, {cx + 5, cy}, {cx - 5, cy}}, kRed);
    k.poly({{cx, cy + 21}, {cx - 5, cy}, {cx + 5, cy}}, {236, 232, 222, 255});
    k.polyline({{cx, cy + 21}, {cx - 5, cy}, {cx, cy - 21}, {cx + 5, cy}, {cx, cy + 21}}, 0.8f, kMapInk);
}

}  // namespace

SDL_FPoint map_spot(const std::string& id) {
    if (const Spot* s = spot(id)) return {s->x, s->y};
    return {-1000, -1000};
}

SDL_FRect map_hit_rect(const std::string& id) {
    const SDL_FPoint p = map_spot(id);
    return {p.x - 46, p.y - 30, 92, 76};
}

void draw_map(Kit& k, const MapView& v) {
    k.fill({0, 32, 854, 448}, {0, 0, 0, 120});  // the shop behind, dimmed
    k.shadow(kMapBoard, 3, 6, 160);
    k.wood(kMapBoard);
    k.frame(kMapBoard, {60, 36, 18, 255}, 1.2f);
    const SDL_FRect pp = kMapPaper;
    k.fill(pp, {241, 230, 200, 255});
    k.frame(pp, {90, 62, 34, 255}, 1.2f);
    // faint grid
    for (float x = pp.x + 96; x < pp.x + pp.w; x += 192) k.line(x, pp.y, x, pp.y + pp.h, 0.6f, {200, 186, 150, 120});
    for (float y = pp.y + 120; y < pp.y + pp.h; y += 120) k.line(pp.x, y, pp.x + pp.w, y, 0.6f, {200, 186, 150, 120});
    // the field, the woods, the river, the roads
    k.poly(pts({{75, 620}, {330, 570}, {505, 640}, {430, 840}, {75, 840}}), kField);
    {
        uint32_t s = 7;
        auto rnd = [&]() { s = s * 1664525u + 1013904223u; return float(s >> 8) / float(1u << 24); };
        for (int i = 0; i < 46; ++i) {
            const SDL_FPoint p = mk(1170 + rnd() * 270, 170 + rnd() * 215);
            k.disc(p.x, p.y, 5.6f, kTreeEdge);
            k.disc(p.x, p.y, 4.6f, kTree);
        }
    }
    k.polyline(pts({{830, 105}, {852, 250}, {880, 275}, {848, 420}, {862, 600}, {880, 840}}), 9, kRiver);
    road(k, pts({{430, 105}, {398, 240}, {408, 435}}));
    road(k, pts({{75, 455}, {408, 435}, {660, 488}, {1000, 465}, {1505, 495}}));
    road(k, pts({{660, 488}, {645, 640}, {610, 840}}));
    road(k, pts({{1030, 680}, {1200, 755}}));
    road(k, pts({{1000, 465}, {1030, 680}}));
    compass(k, 80, 100);
    if (!v.weather.empty()) {
        const float w = k.text_w(Face::label, 10, v.weather) + 22;
        const SDL_FRect r{pp.x + pp.w - w - 8, pp.y + 6, w, 24};
        k.round_fill(r, 3, {40, 38, 36, 235});
        k.text(Face::label, 10, r.x + r.w / 2, r.y + 6, v.weather, kWhite, Align::center);
    }
    // the places
    for (const auto& pl : v.places) {
        const SDL_FPoint s = map_spot(pl.id);
        if (s.x < 0) continue;
        const bool hot = pl.id == v.hot;
        if (hot) {
            k.ring(s.x, s.y + 8, 44, 1.6f, pl.shut || pl.locked ? kPencil : kGold);
        }
        picture(k, pl.id, s.x, s.y, pl.locked);
        const float ny = s.y + 29;
        if (pl.locked) {
            k.text(Face::chalk, 12, s.x, ny, pl.name + "?", kPencil, Align::center);
            if (!pl.line.empty()) k.text(Face::chalk, 8.5f, s.x, ny + 14, "(" + pl.line + ")", kPencil, Align::center);
        } else {
            k.text(Face::marker, 13, s.x, ny, pl.name, kMapInk, Align::center);
        }
        if (pl.here) {
            k.poly({{s.x, s.y + 21}, {s.x + 5, s.y + 29}, {s.x - 5, s.y + 29}}, kRed);
            k.text(Face::marker, 8.5f, s.x, ny + 15, "YOU ARE HERE", kRed, Align::center);
        }
        if (pl.news && !pl.locked) {
            k.disc(s.x + 33, s.y - 22, 4.2f, {120, 20, 16, 255});
            k.disc(s.x + 33, s.y - 22, 3.4f, {226, 52, 40, 255});
        }
        if (!pl.banner.empty() && !pl.locked) {
            const float w = k.text_w(Face::plate, 5.5f, pl.banner) + 8;
            const SDL_FRect b{s.x - w / 2, s.y - 26, w, 9};
            k.fill(b, kGold);
            k.frame(b, kMapInk, 0.7f);
            k.text(Face::plate, 5.5f, s.x, b.y + 1.6f, pl.banner, kMapInk, Align::center);
        }
    }
    // paper tags: the news, pinned near their place
    for (const auto& t : v.tags) {
        const Spot* s = spot(t.place);
        if (!s) continue;
        std::vector<std::string> lines;
        size_t a = 0;
        while (a <= t.text.size()) {
            const size_t b = t.text.find('\n', a);
            lines.push_back(t.text.substr(a, b == std::string::npos ? std::string::npos : b - a));
            if (b == std::string::npos) break;
            a = b + 1;
        }
        float w = 60;
        for (const auto& l : lines) w = std::max(w, k.text_w(Face::hand, 10, l) + 26);
        const SDL_FRect r{s->tx, s->ty, w, 9 + 11.5f * float(lines.size())};
        k.tag(r);
        for (size_t i = 0; i < lines.size(); ++i) k.text(Face::hand, 10, r.x + 7, r.y + 4 + 11.5f * float(i), lines[i], kBlue);
    }
    // the pointed-at place: where it is and what's there
    for (const auto& pl : v.places) {
        if (pl.id != v.hot) continue;
        const SDL_FPoint s = map_spot(pl.id);
        std::string head = pl.name;
        for (auto& c : head) c = char(std::toupper(static_cast<unsigned char>(c)));
        const std::string sub = pl.locked ? pl.line : pl.here ? "You are here" : (pl.line.empty() ? "" : pl.line + "  ·  ") + (pl.shut ? "not right now" : "click to go");
        const float w = std::max(k.text_w(Face::plate, 8.5f, head), k.text_w(Face::label, 9, sub)) + 26;
        float x = std::clamp(s.x - w / 2, kMapPaper.x + 4, kMapPaper.x + kMapPaper.w - w - 4);
        float y = s.y + 58;
        if (y + 36 > kMapPaper.y + kMapPaper.h) y = s.y - 70;
        const SDL_FRect r{x, y, w, 36};
        k.shadow(r, 3, 3, 120);
        k.round_fill(r, 3, {36, 34, 32, 240});
        k.text(Face::plate, 8.5f, r.x + r.w / 2, r.y + 5, head, kGold, Align::center);
        k.text(Face::label, 9, r.x + r.w / 2, r.y + 20, sub, kWhite, Align::center);
    }
    // the hint bar under the board
    const char* hints[2][3][2] = {{{"Click", "Go there"}, {"G / Esc", "Close"}, {"", ""}},
                                  {{"A", "Go"}, {"B", "Close"}, {"Stick", "Move"}}};
    float x = 36;
    for (const auto& h : hints[v.pad ? 1 : 0]) {
        if (!*h[0]) continue;
        const float kw = k.text_w(Face::plate, 6.5f, h[0]) + 10;
        k.round_fill({x, 466, kw, 11}, 5, {226, 222, 214, 255});
        k.text(Face::plate, 6.5f, x + kw / 2, 467.6f, h[0], kMapInk, Align::center);
        k.text(Face::label, 9, x + kw + 4, 466, h[1], kWhite);
        x += kw + 12 + k.text_w(Face::label, 9, h[1]) + 14;
    }
}

std::string map_hit(const MapView& v, SDL_FPoint p) {
    auto in = [&](const SDL_FRect& r) { return p.x >= r.x && p.y >= r.y && p.x < r.x + r.w && p.y < r.y + r.h; };
    for (const auto& pl : v.places)
        if (in(map_hit_rect(pl.id))) return pl.id;
    if (!in(kMapBoard)) return "close";
    return {};
}

void draw_wall_map(Kit& k, bool hot, SDL_FRect r) {
    k.shadow(r, 1, 3, 110);
    k.wood(r);
    const SDL_FRect in{r.x + 5, r.y + 5, r.w - 10, r.h - 10};
    k.fill(in, {241, 230, 200, 255});
    k.polyline({{in.x + in.w * 0.35f, in.y}, {in.x + in.w * 0.42f, in.y + in.h * 0.55f}, {in.x + in.w * 0.35f, in.y + in.h}}, 1.6f, kRoad);
    k.polyline({{in.x, in.y + in.h * 0.6f}, {in.x + in.w * 0.42f, in.y + in.h * 0.55f}, {in.x + in.w, in.y + in.h * 0.45f}}, 1.6f, kRoad);
    k.disc(in.x + in.w * 0.2f, in.y + in.h * 0.3f, 2.4f, kRed);
    k.disc(in.x + in.w * 0.72f, in.y + in.h * 0.25f, 2.4f, {40, 90, 200, 255});
    k.disc(in.x + in.w * 0.25f, in.y + in.h * 0.8f, 2.4f, kAmber);
    k.fill({in.x + in.w * 0.6f, in.y + in.h * 0.62f, in.w * 0.32f, in.h * 0.22f}, {250, 248, 240, 255});
    k.text(Face::plate, 6, in.x + in.w * 0.36f, in.y + in.h * 0.66f, "MAP", kMapInk);
    if (hot) k.frame({r.x - 1.5f, r.y - 1.5f, r.w + 3, r.h + 3}, kGold, 1.6f);
}

}  // namespace gh::nd
