#include "recap.h"

#include <algorithm>
#include <cmath>

#include "career.h"
#include "jobs.h"
#include "mechanic.h"

namespace gh::recap {

namespace {
std::string money(double v) {
    std::string s = std::to_string(long(std::llround(v)));
    for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ",");
    return "$" + s;
}
double stat(const Mechanic& m, const char* k) {
    auto it = m.stats.find(k);
    return it == m.stats.end() ? 0 : it->second;
}
std::string plural(int n, const std::string& one, const std::string& many) { return std::to_string(n) + " " + (n == 1 ? one : many); }
}  // namespace

bool story_finished(const Mechanic& m, const std::vector<Job>& jobs) {
    if (!chapter1_done(m, jobs)) return false;
    for (int a = 0; a < int(kActs.size()); ++a)
        if (!act_done(m, jobs, a)) return false;
    return story_range_done(m, jobs, kChapter3First, kChapter3Last) && story_range_done(m, jobs, kChapter4First, kChapter4Last) &&
           story_range_done(m, jobs, kChapter5First, kChapter5Last);
}

bool finale_due(const Mechanic& m, const std::vector<Job>& jobs) {
    return !m.sandbox && stat(m, "finale") < 1 && story_finished(m, jobs);
}

void mark_seen(Mechanic& m) { m.stats["finale"] = 1; }

const std::vector<Farewell>& farewells() {
    static const std::vector<Farewell> f = {
        {"Old Hank", "hank", "The convoy made it. Every rig in three counties, and half of them went through your shop. My father would have liked you."},
        {"Mrs. Pickett", "pickett", "Walter would have liked you too, dear. You never once touched anything I didn't ask you to."},
        {"Ranger Rita", "foxy", "The bear says hello. I told the county you're the only mechanic I trust with a park truck."},
        {"Mort", "mort", "Old Number 7 still starts on the first kick. So do I, most mornings."},
        {"Max Throttle", "cigar", "If you ever get bored of all this, there's a pit box with your name on it."},
        {"", "teen", "I'm opening my own shop someday. Don't worry. I'll send you the hard ones."},
    };
    return f;
}

std::vector<Line> lines(const Mechanic& m, const Facts& f) {
    std::vector<Line> out;
    auto add = [&](Line::Kind k, std::string w) { out.push_back({k, std::move(w)}); };
    add(Line::title, m.name.empty() ? "Your Career" : m.name + "'s Garage");
    if (!f.rank.empty()) add(Line::text, f.rank);
    add(Line::gap, "");
    add(Line::head, "On the Job");
    const int story = m.completed_job_count();
    add(Line::text, plural(story, "story job", "story jobs") + ", " + plural(m.random_done, "walk-in", "walk-ins"));
    int fixed = 0;
    for (const auto& [k, n] : f.fixed_by_kind) fixed += n;
    if (fixed > 0) {
        static const std::vector<std::pair<std::string, std::pair<const char*, const char*>>> names = {
            {"car", {"car", "cars"}}, {"bike", {"bike", "bikes"}}, {"atv", {"ATV", "ATVs"}}, {"kart", {"kart", "karts"}},
            {"rig", {"big rig", "big rigs"}}, {"rv", {"motorhome", "motorhomes"}}, {"camper", {"camper", "campers"}},
            {"trailer", {"trailer", "trailers"}}};
        std::string parts;
        for (const auto& [key, w] : names)
            if (auto it = f.fixed_by_kind.find(key); it != f.fixed_by_kind.end() && it->second > 0)
                parts += (parts.empty() ? "" : ", ") + plural(it->second, w.first, w.second);
        add(Line::text, "Vehicles sent home: " + std::to_string(fixed));
        if (!parts.empty()) add(Line::text, parts);
    }
    if (const int h = m.work_time / 3600; h > 0) add(Line::text, plural(h, "hour", "hours") + " under the hood");
    add(Line::gap, "");
    add(Line::head, "The Money");
    add(Line::text, "Earned: " + money(stat(m, "earned")));
    if (const double b = stat(m, "best_job"); b > 0) add(Line::text, "Best job: " + money(b));
    if (const double s = stat(m, "best_sale"); s > 0) add(Line::text, "Best sale: " + money(s));
    if (const int bought = int(stat(m, "cars_bought")); bought > 0) add(Line::text, plural(bought, "car bought at auction", "cars bought at auction"));
    if (const int t = int(stat(m, "trades")); t > 0) add(Line::text, plural(t, "trade taken", "trades taken"));
    add(Line::gap, "");
    // the best dyno sheet
    int best_hp = -1;
    std::string best_car;
    for (const auto& w : m.dyno_wall)
        if (w.sheet.hp > best_hp) { best_hp = w.sheet.hp; best_car = w.name; }
    if (best_hp > 0) {
        add(Line::head, "Best Dyno Pull");
        add(Line::text, std::to_string(best_hp) + " hp" + (best_car.empty() ? "" : ", " + best_car));
        add(Line::gap, "");
    }
    add(Line::head, "The People");
    if (const int met = int(stat(m, "people_met")); met > 0) add(Line::text, plural(met, "customer", "customers") + " through the door");
    if (const int r = int(stat(m, "best_regular")); r > 1) add(Line::text, "Most loyal regular: " + plural(r, "job", "jobs"));
    if (const int fc = int(stat(m, "found_cars")); fc > 0) add(Line::text, plural(fc, "car found for a customer", "cars found for customers"));
    std::vector<const Staff*> crew;
    for (const auto& s : m.staff) crew.push_back(&s);
    std::sort(crew.begin(), crew.end(), [](const Staff* a, const Staff* b) { return a->jobs > b->jobs; });
    if (!crew.empty()) {
        std::string names;
        for (size_t i = 0; i < crew.size() && i < 4; ++i) names += (names.empty() ? "" : ", ") + crew[i]->name;
        add(Line::text, "Crew who stuck around: " + names);
    }
    add(Line::gap, "");
    add(Line::head, "Keepsakes");
    if (const int rc = m.reward_cars; rc > 0) add(Line::text, plural(rc, "car taken instead of a fee", "cars taken instead of a fee"));
    if (const int ph = int(stat(m, "phoenix")); ph > 0) add(Line::text, plural(ph, "junked chassis brought back", "junked chassis brought back"));
    if (const int p = int(stat(m, "photos")); p > 0) add(Line::text, plural(p, "photo", "photos") + " on file");
    if (f.badges_total > 0) add(Line::text, "Badges: " + std::to_string(f.badges) + " of " + std::to_string(f.badges_total));
    add(Line::gap, "");
    add(Line::gap, "");
    add(Line::head, "Gearhead Garage");
    add(Line::text, "The original game: Ratloop, 1999");
    add(Line::text, "Rebuilt, with five chapters of new stories,");
    add(Line::text, "for one more shift in the garage");
    add(Line::gap, "");
    add(Line::text, "Thanks to every customer who ever");
    add(Line::text, "said \"don't touch anything else\"");
    add(Line::gap, "");
    add(Line::gap, "");
    add(Line::head, "The bay lights stay on.");
    add(Line::text, "There's always another car.");
    // a heading with nothing under it (a short career) is left out
    std::vector<Line> kept;
    for (size_t i = 0; i < out.size(); ++i)
        if (out[i].kind != Line::head || (i + 1 < out.size() && out[i + 1].kind == Line::text)) kept.push_back(out[i]);
    return kept;
}

namespace {
constexpr float kSpeed = 24.0f;  // pixels a second
float line_h(const Line& l, const Fonts& f) {
    switch (l.kind) {
        case Line::title: return float(f.dialog_title.height()) + 10;
        case Line::head: return float(f.dialog_title.height()) + 4;
        case Line::text: return float(f.standard.height()) + 3;
        case Line::gap: return 14;
    }
    return 14;
}
}  // namespace

void Roll::start(std::vector<Line> l, unsigned now_ms) {
    lines_ = std::move(l);
    start_ = now_ms;
    open_ = !lines_.empty();
}

float Roll::height(const Fonts& f) const {
    float h = 0;
    for (const auto& l : lines_) h += line_h(l, f);
    return h;
}

void Roll::draw(Draw2D& d, const Fonts& f, unsigned now_ms) {
    if (!open_) return;
    const float w = float(d.layout.width()), H = float(Draw2D::kHeight);
    d.fill_rect({0, 0, w, H}, {0, 0, 0, 255});
    const float t = float(now_ms - start_) / 1000.0f;
    float y = H - t * kSpeed;
    if (y + height(f) < -10) { open_ = false; return; }
    for (const auto& l : lines_) {
        const float h = line_h(l, f);
        if (y > -h && y < H && l.kind != Line::gap) {
            const BitmapFont& font = l.kind == Line::text ? f.standard : f.dialog_title;
            const std::string s = font.fit(l.words, int(w) - 40);
            font.draw(d, s, std::floor((w - float(font.width(s))) / 2), std::floor(y));
        }
        y += h;
    }
    d.fill_rect({0, H - 2, w, 2}, {214, 160, 24, 255});  // a mustard rule along the bottom, like the dialog frames
    d.fill_rect({0, 0, w, 2}, {214, 160, 24, 255});
}

}  // namespace gh::recap
