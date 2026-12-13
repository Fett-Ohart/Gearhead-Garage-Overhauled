#include "dyno.h"

#include <algorithm>
#include <cmath>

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

bool dyno_current(const DynoSheet& s, const Perf& now) {
    return s.ran() && s.hp == std::max(0, now.hp) && s.handling == now.handling && s.looks == now.looks;
}

float dyno_price_factor(const DynoSheet& s, const Perf& now) { return dyno_current(s, now) ? 1.03f : 1.0f; }

std::string dyno_line(const DynoSheet& s) {
    if (!s.ran()) return {};
    return "Dyno " + std::to_string(s.hp) + " hp (stock " + std::to_string(s.factory) + ")";
}

}  // namespace gh
