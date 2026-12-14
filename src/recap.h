// Enhanced finale (gap-check N11): once every story chapter is done, the regulars say goodbye in a few closing
// boxes, then a recap of the career scrolls up the screen with the credits, and free play goes on.
#pragma once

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

// A closing box: who says it (story face id for the picture, "" for none) and their line.
struct Farewell { std::string name, face, text; };
const std::vector<Farewell>& farewells();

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
