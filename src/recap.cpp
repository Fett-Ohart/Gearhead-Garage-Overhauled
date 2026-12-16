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
        {"Old Hank", "hank", "The convoy made it. Here's to the next ten years of rigs through that door. I brought you the photo.",
         {117, 118, 119, 120, 262, 271},
         {"My grandson bought his first truck. Told him there's only one shop in the county.",
          "Harvest again. Same truck, same trouble, same mechanic.",
          "The convoy's doing it again next spring. Better get her ready."}},
        {"Mrs. Pickett", "pickett", "Walter would have raised a glass to you, dear, so I will. My pie recipe is for your wall.",
         {101, 103, 105, 107, 109, 133},
         {"Tyler borrowed the car again. I'm told that's why it looks like this.",
          "I brought pie. And the car. Mostly the pie.",
          "Walter's old car still turns heads at church. Let's keep it that way."}},
        {"Ranger Rita", "foxy", "To the only mechanic I trust with a park truck! The bear sent you a sticker.",
         {100, 102, 104, 106, 108},
         {"The bear is back. So am I.",
          "New trail, new rocks, same ranger.",
          "The county finally gave me a budget. I'm spending it here."}},
        {"Mort", "mort", "Old Number 7 still starts on the first kick. Here's my lucky wrench. It's turned enough bolts for me.",
         {224, 269},
         {"Number 7's fine. This one's my neighbor's. He doesn't know I'm here.",
          "Still got that wrench? Good. You'll need it.",
          "Don't tell anyone, but I miss this place."}},
        {"Max Throttle", "cigar", "To the best pit crew I never had! Keep the flag. You earned the checkers.",
         {125, 127, 129, 136},
         {"New season, new car, same mechanic. Don't let me down.",
          "The team's chase truck needs you. So do I.",
          "Pit box is still open, you know. No? Fine. Fix this then."}},
        {"Kyle", "teen", "Got my first paycheck at a real garage. I framed the stub for you. You taught me most of it.",
         {},
         {"I'm a real mechanic now. This one's still too hard for me.",
          "My boss says hi. Okay, he doesn't know you. But hi.",
          "I saved up for my own car. It's already broken."}},
    };
    return f;
}

const Farewell* regular(const std::string& face) {
    for (const auto& f : farewells())
        if (f.face == face) return &f;
    return nullptr;
}

std::vector<const Farewell*> party(const Mechanic& m, const std::function<int(const std::string&)>& jobs_with) {
    std::vector<const Farewell*> out;
    for (const auto& f : farewells()) {
        bool came = false;
        for (int id : f.story_jobs) came = came || m.job_done(id);
        if (f.story_jobs.empty()) came = jobs_with && jobs_with(f.face) > 0;
        if (came) out.push_back(&f);
    }
    return out;
}

std::string guest_toast(const std::string& name, float roll) {
    static const char* t[] = {"%s here. You fixed every car I ever wrecked. Cheers to that.",
                              "%s raises a glass. To the shop that never once said no to me.",
                              "%s here. I've been back more times than I can count. Here's to more.",
                              "%s says: best mechanic in town, and I've tried them all."};
    std::string s = t[std::min(3, int(roll * 4.0f))];
    s.replace(s.find("%s"), 2, name);
    return s;
}

std::vector<std::string> keepsakes(const Mechanic& m) {
    std::vector<std::string> out;
    for (const auto& f : farewells())
        if (stat(m, ("keepsake:" + f.face).c_str()) > 0) out.push_back(f.face);
    return out;
}

void give_keepsake(Mechanic& m, const std::string& face) { m.stats["keepsake:" + face] = 1; }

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
    add(Line::head, "Gearhead Garage: Overhauled");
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
    add(Line::gap, "");
    add(Line::head, "Open for business.");
    // a heading with nothing under it (a short career) is left out
    std::vector<Line> kept;
    for (size_t i = 0; i < out.size(); ++i)
        if (out[i].kind != Line::head || i + 1 == out.size() || out[i + 1].kind == Line::text) kept.push_back(out[i]);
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
