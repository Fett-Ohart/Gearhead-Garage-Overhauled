#include "dyno.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "engine_sound.h"
#include "jobs.h"
#include "kinds.h"

namespace gh {

std::string dyno_refusal(const Auto& car) {
    const CarDef& def = car.def();
    if (!kind_profile(def).engine || stock_horsepower(def) < 0) return "Nothing to run: it has no engine.";
    if (!car_complete(car, 0)) return "It has to be all there to go on the dyno.";
    if (engine_start(car) != EngineStart::runs) return "It won't start, so it can't go on the dyno.";
    return {};
}

void dyno_rpm(const CarDef& def, int& peak_rpm, int& redline) {
    const std::string g = engine_group(engine_type(def));
    struct R { const char* group; int peak, red; };
    static const R table[] = {{"diesel", 2100, 2800}, {"truck", 4000, 4800}, {"v8", 5200, 6000},  {"family", 5400, 6200},
                              {"small", 6000, 6800},  {"buggy", 4400, 5200}, {"race", 11000, 12500}, {"inline4", 11000, 13000},
                              {"vtwin", 5200, 6000},  {"ptwin", 8500, 10000}, {"twostroke", 8500, 9500}, {"scooter", 7500, 8500},
                              {"sleigh", 900, 1200}};
    peak_rpm = 5200;
    redline = 6000;
    for (const auto& r : table)
        if (g == r.group) { peak_rpm = r.peak; redline = r.red; }
}

DynoSheet dyno_run(const Auto& car, const PerfPaint& paint, unsigned seed, int work_time) {
    DynoSheet s;
    const Perf p = perf_scores(car, paint);
    s.hp = std::max(0, p.hp);
    s.factory = std::max(0, stock_horsepower(car.def()));
    s.handling = p.handling;
    s.looks = p.looks;
    s.comfort = p.comfort;
    s.run = work_time;
    dyno_rpm(car.def(), s.peak_rpm, s.redline);
    const float lo = std::min(1000.0f, float(s.redline) * 0.3f);
    const float xp = (float(s.peak_rpm) - lo) / std::max(1.0f, float(s.redline) - lo);
    // a worn engine pulls unevenly: up to 6% wobble at worn out
    const float rough = std::clamp((3.0f - engine_condition(car)) / 3.0f, 0.0f, 1.0f) * 0.06f;
    unsigned r = seed * 2654435761u + 12345u;
    auto rnd = [&]() { r = r * 1664525u + 1013904223u; return float((r >> 8) & 0xFFFF) / 65535.0f - 0.5f; };
    s.curve.resize(kDynoPoints);
    float top = 0;
    for (int i = 0; i < kDynoPoints; ++i) {
        const float x = float(i) / float(kDynoPoints - 1);
        float v = x <= xp ? 0.28f + 0.72f * std::pow(std::sin(1.5707963f * x / std::max(0.05f, xp)), 1.1f)
                          : 1.0f - 2.2f * (x - xp) * (x - xp) / std::max(0.05f, (1 - xp) * (1 - xp)) * 0.18f;
        v = std::max(0.08f, v) * (1.0f + rough * rnd());
        s.curve[size_t(i)] = v;
        top = std::max(top, v);
    }
    for (float& v : s.curve) v /= top;  // the peak reads exactly the car's horsepower
    return s;
}

float dyno_curve_at(const DynoSheet& s, float x) {
    if (s.curve.empty()) return 0;
    const float f = std::clamp(x, 0.0f, 1.0f) * float(s.curve.size() - 1);
    const size_t i = std::min(s.curve.size() - 2, size_t(f));
    const float t = f - float(i);
    return s.curve[i] * (1 - t) + s.curve[i + 1] * t;
}

float dyno_rpm_at(const DynoSheet& s, float x) {
    const float lo = std::min(1000.0f, float(s.redline) * 0.3f);
    return lo + (float(s.redline) - lo) * std::clamp(x, 0.0f, 1.0f);
}

float dyno_torque_at(const DynoSheet& s, float x) {
    if (!s.ran() || s.redline <= 0) return 0;
    const float rpm = std::max(100.0f, dyno_rpm_at(s, x));
    const float lo = std::min(1000.0f, float(s.redline) * 0.3f);
    const float xp = std::clamp((float(s.peak_rpm) - lo) / std::max(1.0f, float(s.redline) - lo), 0.05f, 1.0f);
    const float t = std::clamp(x / (xp * 0.6f), 0.0f, 1.0f);
    const float ramp = 0.6f + 0.4f * t * t * (3 - 2 * t);
    return float(s.hp) * dyno_curve_at(s, x) * 5252.0f / rpm * ramp;
}

int dyno_peak_torque(const DynoSheet& s, int* at_rpm) {
    float best = 0, bx = 0;
    for (int i = 0; i <= 96; ++i) {
        const float x = float(i) / 96.0f, v = dyno_torque_at(s, x);
        if (v > best) { best = v; bx = x; }
    }
    if (at_rpm) *at_rpm = int(std::lround(dyno_rpm_at(s, bx) / 50.0f)) * 50;
    return int(std::lround(best));
}

bool dyno_current(const DynoSheet& s, const Perf& now) {
    return s.ran() && s.hp == std::max(0, now.hp) && s.handling == now.handling && s.looks == now.looks;
}

float dyno_price_factor(const DynoSheet& s, const Perf& now) { return dyno_current(s, now) ? 1.03f : 1.0f; }

std::string dyno_line(const DynoSheet& s) {
    if (!s.ran()) return {};
    return "Dyno " + std::to_string(s.hp) + " hp (stock " + std::to_string(s.factory) + ")";
}

}  // namespace gh

namespace gh {

nlohmann::json dyno_to_json(const DynoSheet& d) {
    if (!d.ran()) return nlohmann::json::object();
    return {{"hp", d.hp}, {"factory", d.factory}, {"handling", d.handling}, {"looks", d.looks}, {"comfort", d.comfort},
            {"peak_rpm", d.peak_rpm}, {"redline", d.redline}, {"run", d.run}, {"curve", d.curve}};
}

DynoSheet dyno_from_json(const nlohmann::json& dj) {
    DynoSheet d;
    if (!dj.is_object()) return d;
    d.hp = std::clamp(dj.value("hp", -1), -1, 5000);
    d.factory = std::clamp(dj.value("factory", -1), -1, 5000);
    d.handling = std::clamp(dj.value("handling", 0), 0, 100);
    d.looks = std::clamp(dj.value("looks", 0), 0, 100);
    d.comfort = std::clamp(dj.value("comfort", -1), -1, 100);
    d.peak_rpm = std::clamp(dj.value("peak_rpm", 0), 0, 30000);
    d.redline = std::clamp(dj.value("redline", 0), 0, 30000);
    d.run = std::max(0, dj.value("run", 0));
    if (dj.contains("curve") && dj["curve"].is_array() && dj["curve"].size() == size_t(kDynoPoints))
        for (const auto& v : dj["curve"]) d.curve.push_back(v.is_number() ? std::clamp(v.get<float>(), 0.0f, 1.5f) : 0.0f);
    if (d.curve.size() != size_t(kDynoPoints)) { d.hp = -1; d.curve.clear(); }
    return d;
}

namespace {
bool better(const DynoBest& a, const DynoBest& b) {
    const int ga = a.sheet.hp - a.sheet.factory, gb = b.sheet.hp - b.sheet.factory;
    if (ga != gb) return ga > gb;
    return a.sheet.hp > b.sheet.hp;
}
}  // namespace

namespace {
// best first, pinned sheets kept: past kDynoWall the worst unpinned ones go
void wall_trim(std::vector<DynoBest>& wall) {
    std::stable_sort(wall.begin(), wall.end(), better);
    while (wall.size() > kDynoWall) {
        auto it = std::find_if(wall.rbegin(), wall.rend(), [](const DynoBest& w) { return !w.pinned; });
        if (it == wall.rend()) break;
        wall.erase(std::next(it).base());
    }
}
}  // namespace

bool dyno_wall_add(std::vector<DynoBest>& wall, const DynoBest& b) {
    if (!b.sheet.ran()) return false;
    for (auto& w : wall)
        if (w.car_id == b.car_id) {  // one sheet per model: the better one stays, a pinned one stays put
            if (w.pinned || !better(b, w)) return false;
            w = b;
            wall_trim(wall);
            return true;
        }
    wall.push_back(b);
    wall_trim(wall);
    return std::any_of(wall.begin(), wall.end(), [&](const DynoBest& w) { return w.car_id == b.car_id; });
}

bool pull_wall_add(std::vector<DynoBest>& wall, const DynoBest& b) {
    const bool changed = dyno_wall_add(wall, b);
    if (wall.size() > kPullWall) wall.resize(kPullWall);  // best first: the rest come down
    return changed && std::any_of(wall.begin(), wall.end(), [&](const DynoBest& w) { return w.car_id == b.car_id; });
}

bool dyno_wall_pin(std::vector<DynoBest>& wall, const DynoBest& b) {
    if (!b.sheet.ran()) return false;
    DynoBest p = b;
    p.pinned = true;
    for (auto& w : wall)
        if (w.car_id == b.car_id) { w = p; wall_trim(wall); return true; }
    if (std::count_if(wall.begin(), wall.end(), [](const DynoBest& w) { return w.pinned; }) >= long(kDynoWall)) return false;
    wall.push_back(p);
    wall_trim(wall);
    return true;
}

void dyno_wall_unpin(std::vector<DynoBest>& wall, int car_id) {
    for (auto& w : wall)
        if (w.car_id == car_id) w.pinned = false;
    wall_trim(wall);
}

bool dyno_wall_pinned(const std::vector<DynoBest>& wall, int car_id) {
    for (const auto& w : wall)
        if (w.car_id == car_id) return w.pinned;
    return false;
}

nlohmann::json dyno_wall_to_json(const std::vector<DynoBest>& wall) {
    nlohmann::json a = nlohmann::json::array();
    for (const auto& w : wall)
        if (w.sheet.ran()) {
            a.push_back({{"car", w.car_id}, {"name", w.name}, {"sheet", dyno_to_json(w.sheet)}});
            if (w.pinned) a.back()["pinned"] = true;
        }
    return a;
}

std::vector<DynoBest> dyno_wall_from_json(const nlohmann::json& j) {
    std::vector<DynoBest> wall;
    if (!j.is_array()) return wall;
    for (const auto& e : j) {
        if (!e.is_object()) continue;
        DynoBest b;
        b.car_id = e.value("car", 0);
        b.name = e.value("name", std::string());
        if (e.contains("sheet")) b.sheet = dyno_from_json(e["sheet"]);
        if (e.value("pinned", false)) dyno_wall_pin(wall, b);
        else dyno_wall_add(wall, b);
    }
    return wall;
}

namespace {
// 3x5 digits for the pictures (bit rows, top first, 3 bits left to right)
const uint8_t kDigits[10][5] = {{7, 5, 5, 5, 7}, {2, 6, 2, 2, 7}, {7, 1, 7, 4, 7}, {7, 1, 7, 1, 7}, {5, 5, 7, 1, 1},
                                {7, 4, 7, 1, 7}, {7, 4, 7, 5, 7}, {7, 1, 1, 2, 2}, {7, 5, 7, 5, 7}, {7, 5, 7, 1, 7}};

struct Canvas {
    Image im;
    Canvas(int w, int h, uint8_t r, uint8_t g, uint8_t b) {
        im.width = w;
        im.height = h;
        im.rgba.resize(size_t(w * h * 4));
        for (int i = 0; i < w * h; ++i) { im.rgba[size_t(i * 4)] = r; im.rgba[size_t(i * 4 + 1)] = g; im.rgba[size_t(i * 4 + 2)] = b; im.rgba[size_t(i * 4 + 3)] = 255; }
    }
    void px(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
        if (x < 0 || y < 0 || x >= im.width || y >= im.height) return;
        uint8_t* p = &im.rgba[size_t((y * im.width + x) * 4)];
        p[0] = r; p[1] = g; p[2] = b;
    }
    void fill(int x0, int y0, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
        for (int y = y0; y < y0 + h; ++y)
            for (int x = x0; x < x0 + w; ++x) px(x, y, r, g, b);
    }
    void number(int n, int x, int y, int scale, uint8_t r, uint8_t g, uint8_t b) {
        const std::string t = std::to_string(std::max(0, n));
        for (char c : t) {
            const uint8_t* d = kDigits[c - '0'];
            for (int row = 0; row < 5; ++row)
                for (int col = 0; col < 3; ++col)
                    if (d[row] & (4 >> col)) fill(x + col * scale, y + row * scale, scale, scale, r, g, b);
            x += 4 * scale;
        }
    }
    static int number_width(int n, int scale) { return int(std::to_string(std::max(0, n)).size()) * 4 * scale - scale; }
    // the curve in a box: thick line, rising to the peak
    void curve(const DynoSheet& s, int x0, int y0, int w, int h, float top, uint8_t r, uint8_t g, uint8_t b, int thick) {
        int last = -1;
        for (int i = 0; i < w; ++i) {
            const float v = float(s.hp) * dyno_curve_at(s, float(i) / float(std::max(1, w - 1)));
            const int y = y0 + h - 1 - int(std::lround(float(h - 1) * std::clamp(v / top, 0.0f, 1.0f)));
            const int a = last < 0 ? y : std::min(last, y), z = last < 0 ? y : std::max(last, y);
            for (int yy = a; yy <= z; ++yy) fill(x0 + i, yy, thick, thick, r, g, b);
            last = y;
        }
    }
};
}  // namespace

Image dyno_sheet_picture(const DynoSheet& s, unsigned seed) {
    const int W = 96, H = 128;
    // printer paper, a touch warm, each one a slightly different shade
    const int tint = int(seed % 7u);
    Canvas c(W, H, uint8_t(246 - tint), uint8_t(243 - tint), uint8_t(232 - tint * 2));
    c.fill(0, 0, W, 1, 214, 208, 192); c.fill(0, H - 1, W, 1, 214, 208, 192);
    c.fill(0, 0, 1, H, 214, 208, 192); c.fill(W - 1, 0, 1, H, 214, 208, 192);
    c.fill(6, 5, W - 12, 7, 60, 60, 66);  // the printed header bar
    if (!s.ran()) return c.im;
    // the graph: grid, the factory figure dashed, the curve in red
    const int gx = 8, gy = 18, gw = W - 16, gh = 58;
    const float top = float(std::max(s.hp, s.factory)) * 1.15f + 1.0f;
    for (int i = 0; i <= 4; ++i) c.fill(gx, gy + gh * i / 4, gw, 1, 218, 212, 194);
    for (int i = 0; i <= 6; ++i) c.fill(gx + (gw - 1) * i / 6, gy, 1, gh, 218, 212, 194);
    c.fill(gx, gy, 1, gh, 90, 90, 90); c.fill(gx, gy + gh, gw, 1, 90, 90, 90);
    if (s.factory > 0) {
        const int fy = gy + gh - 1 - int(float(gh - 1) * float(s.factory) / top);
        for (int x = gx; x < gx + gw; x += 5) c.fill(x, fy, 3, 1, 110, 110, 110);
    }
    {  // torque in blue on its own scale
        const float tt = float(std::max(1, dyno_peak_torque(s))) * 1.15f;
        int last = -1;
        for (int i = 0; i < gw; ++i) {
            const float v = dyno_torque_at(s, float(i) / float(std::max(1, gw - 1)));
            const int y = gy + gh - 1 - int(std::lround(float(gh - 1) * std::clamp(v / tt, 0.0f, 1.0f)));
            const int a = last < 0 ? y : std::min(last, y), z = last < 0 ? y : std::max(last, y);
            for (int yy = a; yy <= z; ++yy) c.fill(gx + i, yy, 1, 1, 50, 90, 180);
            last = y;
        }
    }
    c.curve(s, gx, gy, gw, gh, top, 196, 48, 43, 2);
    // the peak in big digits, the factory figure small under it
    const int big = 4, wbig = Canvas::number_width(s.hp, big);
    c.number(s.hp, (W - wbig) / 2, gy + gh + 8, big, 40, 40, 44);
    const int small = 2, wsm = Canvas::number_width(s.factory, small);
    c.number(s.factory, (W - wsm) / 2, gy + gh + 8 + 5 * big + 5, small, 120, 116, 104);
    // a bar along the foot: green for a gain over the factory figure, red when down
    const bool up = s.hp >= s.factory;
    c.fill(8, H - 9, W - 16, 4, up ? 64 : 186, up ? 150 : 52, up ? 72 : 44);
    return c.im;
}

Image dyno_screen_picture(const DynoSheet& s) {
    const int W = 128, H = 80;
    Canvas c(W, H, 12, 14, 16);
    const int gx = 6, gy = 6, gw = W - 12, gh = H - 12;
    for (int i = 0; i <= 4; ++i) c.fill(gx, gy + gh * i / 4, gw, 1, 34, 40, 38);
    for (int i = 0; i <= 8; ++i) c.fill(gx + (gw - 1) * i / 8, gy, 1, gh, 34, 40, 38);
    if (!s.ran()) {
        c.fill(gx, gy + gh / 2, gw, 1, 90, 70, 20);  // waiting: a flat line
        return c.im;
    }
    const float top = float(std::max(s.hp, s.factory)) * 1.15f + 1.0f;
    if (s.factory > 0) {
        const int fy = gy + gh - 1 - int(float(gh - 1) * float(s.factory) / top);
        for (int x = gx; x < gx + gw; x += 6) c.fill(x, fy, 3, 1, 120, 120, 120);
    }
    c.curve(s, gx, gy, gw, gh, top, 242, 183, 5, 2);
    c.number(s.hp, gx + 4, gy + 4, 2, 242, 183, 5);
    return c.im;
}

}  // namespace gh
