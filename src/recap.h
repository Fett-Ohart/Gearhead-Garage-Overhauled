// Enhanced finale (gap-check N11): once every story chapter is done, the regulars throw a send-off party in a few
// boxes and leave keepsakes, then a recap of the career scrolls up the screen with the credits, and free play goes on.
#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "font.h"

namespace gh {
struct Mechanic;
struct Job;
}

namespace gh::recap {

// Every story chapter's main jobs are done (Chapter 1, the five acts of Chapter 2, Chapters 3, 4 and 5). Jobs not in
// the list count as done, like the career rules.
bool story_finished(const Mechanic& m, const std::vector<Job>& jobs);
// Shown once per career (stats "finale").
bool finale_due(const Mechanic& m, const std::vector<Job>& jobs);
void mark_seen(Mechanic& m);

// The send-off party: each regular raises a glass (face = their picture id) and leaves a keepsake for the bay wall
// (ui/keepsakes/<face>.png, stats "keepsake:<face>"). Story regulars come when any of their story jobs is done;
// a random regular (no story jobs) only when you served them (jobs_with).
struct Farewell {
    std::string name, face, text;
    std::vector<int> story_jobs;  // empty: a random customer
    std::vector<std::string> back;  // what they say when they come back with a job after the story (Regulars stay regulars)
};
const std::vector<Farewell>& farewells();
std::vector<const Farewell*> party(const Mechanic& m, const std::function<int(const std::string& face)>& jobs_with);
const Farewell* regular(const std::string& face);
// A toast from one of your own best repeat customers who joins the party (name = what they're called).
std::string guest_toast(const std::string& name, float roll);
// The keepsakes on the wall, oldest first: the faces whose "keepsake:<face>" stat is set.
std::vector<std::string> keepsakes(const Mechanic& m);
void give_keepsake(Mechanic& m, const std::string& face);
// After the finale, now and then a party regular comes back as a random customer (1 in 10 jobs).
constexpr float kRegularBack = 0.1f;

// What the save alone can't tell.
struct Facts {
    std::string rank;                         // "Mekada"
    std::map<std::string, int> fixed_by_kind; // "car", "bike", "rig" ... jobs finished per vehicle kind
    int badges = 0, badges_total = 0;
};
struct Line {
    enum Kind { title, head, text, gap } kind = text;
    std::string words;
};
// The career recap, then the credits.
std::vector<Line> lines(const Mechanic& m, const Facts& f);

// The scrolling roll on screen.
class Roll {
public:
    void start(std::vector<Line> l, unsigned now_ms);
    bool is_open() const { return open_; }
    void close() { open_ = false; }
    // A click or Esc ends it, but not in its first two seconds (Enter pressed through the goodbye boxes doesn't skip it).
    bool can_skip(unsigned now_ms) const { return open_ && now_ms - start_ > 2000; }
    // Draws it over everything (640x480 coordinates, the layout's width); closes itself once the last line is gone.
    void draw(Draw2D& d, const Fonts& f, unsigned now_ms);
    float height(const Fonts& f) const;  // the whole roll, top to bottom
private:
    std::vector<Line> lines_;
    unsigned start_ = 0;
    bool open_ = false;
};

}  // namespace gh::recap
