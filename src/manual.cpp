#include "manual.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <set>

#include "draw2d.h"
#include "font.h"

namespace gh {

namespace {

bool inside(const SDL_FRect& r, float x, float y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }

std::string lower(std::string s) {
    for (auto& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Book (the Catalog's pages, see catalog.cpp: pages 58..308 and 331..581, 105..436).
constexpr float kLeftX = 66, kRightX = 342, kPageW = 232, kTop = 108, kBottom = 428;
const SDL_FRect kClose{332, 48, 167, 33};    // the Go Back To WorkShop plate, relabelled
const SDL_FRect kPrev{42, 436, 81, 13}, kNext{512, 436, 85, 13};  // TURN PAGE arrows (catalog screens.json)
const SDL_FRect kFindBox{210, 452, 150, 18}, kBackBox{368, 452, 56, 18}, kMarkBox{432, 452, 96, 18};  // strip under the book
constexpr float kTabW = 34, kTabH = 104;
constexpr float kTabY[3] = {123, 233, 343};
constexpr float kRow = 18;       // list rows
constexpr float kBodyGap = 6;    // between paragraphs
const SDL_FRect kBig{80, 60, 480, 360};

std::string id_after(const std::string& id, const char* prefix) {
    const size_t n = std::char_traits<char>::length(prefix);
    return id.compare(0, n, prefix) == 0 ? id.substr(n) : std::string();
}

ManualMedia read_media(const nlohmann::json& j) {
    ManualMedia m;
    if (!j.is_object()) return m;
    m.file = j.value("file", "");
    m.caption = j.value("caption", "");
    m.frames = std::max(0, j.value("frames", 0));
    m.ms = std::clamp(j.value("ms", 100), 20, 2000);
    if (j.contains("callouts") && j["callouts"].is_array())
        for (const auto& c : j["callouts"]) {
            if (!c.is_array() || c.size() < 2) continue;
            ManualCallout co;
            co.x = std::clamp(c[0].get<float>(), 0.0f, 1.0f);
            co.y = std::clamp(c[1].get<float>(), 0.0f, 1.0f);
            co.n = c.size() > 2 ? c[2].get<int>() : int(m.callouts.size()) + 1;
            m.callouts.push_back(co);
        }
    return m;
}

std::vector<std::string> strings(const nlohmann::json& j, const char* key) {
    std::vector<std::string> v;
    if (!j.contains(key)) return v;
    const auto& a = j[key];
    if (a.is_string()) v.push_back(a.get<std::string>());
    else if (a.is_array())
        for (const auto& s : a)
            if (s.is_string()) v.push_back(s.get<std::string>());
    return v;
}

}  // namespace

std::string glossary_slug(const std::string& part_name) {
    std::string s;
    for (char c : part_name) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (std::isalnum(u)) s += char(std::tolower(u));
        else if (!s.empty() && s.back() != '_') s += '_';
    }
    while (!s.empty() && s.back() == '_') s.pop_back();
    return s.empty() ? "part" : s;
}

std::string ManualMedia::frame_path(uint64_t now_ms) const {
    if (frames <= 0) return file;
    char buf[16];
    std::snprintf(buf, sizeof buf, "/%03d.png", int((now_ms / uint64_t(std::max(1, ms))) % uint64_t(frames)));
    return file + buf;
}

bool Manual::load(const nlohmann::json& j, std::string* why) {
    auto fail = [&](const std::string& w) { if (why) *why = w; return false; };
    pages_.clear();
    tabs_.clear();
    covers_.clear();
    if (!j.is_object() || !j.contains("tabs") || !j.contains("pages")) return fail("needs tabs and pages");
    std::set<std::string> ids;
    for (const auto& t : j["tabs"]) {
        ManualTab tab;
        tab.id = t.value("id", "");
        tab.label = t.value("label", tab.id);
        tab.title = t.value("title", tab.label);
        tab.left = t.value("side", "right") == "left";
        for (const char* key : {"color", "colour"})  // "colour": tabs written before the American spelling
            if (t.contains(key) && t[key].is_array() && t[key].size() == 3) {
                tab.color = {Uint8(t[key][0].get<int>()), Uint8(t[key][1].get<int>()), Uint8(t[key][2].get<int>()), 255};
                break;
            }
        tab.sections = strings(t, "sections");
        if (tab.id.empty() || !ids.insert("tab:" + tab.id).second) return fail("tab without id or twice: " + tab.id);
        tabs_.push_back(std::move(tab));
    }
    int left = 0, right = 0;
    for (const auto& t : tabs_) (t.left ? left : right)++;
    if (left > 3 || right > 3) return fail("at most 3 tabs a side");
    for (const auto& p : j["pages"]) {
        ManualPage pg;
        pg.id = p.value("id", "");
        pg.tab = p.value("tab", "");
        pg.section = p.value("section", "");
        pg.title = p.value("title", "");
        pg.basics = strings(p, "basics");
        pg.depth = strings(p, "depth");
        if (p.contains("pic")) pg.pic = read_media(p["pic"]);
        if (p.contains("clip")) pg.clip = read_media(p["clip"]);
        pg.see = strings(p, "see");
        pg.screens = strings(p, "screens");
        pg.words = strings(p, "words");
        pg.unlock = p.value("unlock", "");
        pg.live = p.value("live", "");
        pg.live_empty = p.value("live_empty", pg.live_empty);
        if (pg.id.empty() || pg.title.empty()) return fail("page without id or title");
        if (!ids.insert(pg.id).second) return fail("page twice: " + pg.id);
        const ManualTab* tab = nullptr;
        for (const auto& t : tabs_) if (t.id == pg.tab) tab = &t;
        if (!tab) return fail(pg.id + ": unknown tab " + pg.tab);
        if (std::find(tab->sections.begin(), tab->sections.end(), pg.section) == tab->sections.end())
            return fail(pg.id + ": unknown section " + pg.section);
        pages_.push_back(std::move(pg));
    }
    for (const auto& p : pages_)
        for (const auto& s : p.see)
            if (!find_page(s)) return fail(p.id + ": see unknown page " + s);
    if (j.contains("covers") && j["covers"].is_object())
        for (const auto& [title, page] : j["covers"].items()) {
            const std::string id = page.is_string() ? page.get<std::string>() : "";
            if (id != "none" && !find_page(id)) return fail("covers '" + title + "': unknown page " + id);
            covers_.push_back({title, id});
        }
    // Pages keep the order of their tab's sections, then the file's order.
    std::stable_sort(pages_.begin(), pages_.end(), [&](const ManualPage& a, const ManualPage& b) {
        auto ti = [&](const ManualPage& p) {
            for (size_t i = 0; i < tabs_.size(); ++i)
                if (tabs_[i].id == p.tab) {
                    const auto& s = tabs_[i].sections;
                    return int(i) * 1000 + int(std::find(s.begin(), s.end(), p.section) - s.begin());
                }
            return 0;
        };
        return ti(a) < ti(b);
    });
    return true;
}

void Manual::set_extra_pages(std::vector<ManualPage> extra) {
    pages_.erase(std::remove_if(pages_.begin(), pages_.end(), [&](const ManualPage& p) { return p.extra; }), pages_.end());
    for (auto& p : extra) {
        const ManualTab* tab = nullptr;
        for (const auto& t : tabs_) if (t.id == p.tab) tab = &t;
        if (!tab || std::find(tab->sections.begin(), tab->sections.end(), p.section) == tab->sections.end() || find_page(p.id)) continue;
        p.extra = true;
        // After the last page of its tab and section, so the contents keep their order.
        auto at = pages_.end();
        for (auto it = pages_.begin(); it != pages_.end(); ++it)
            if (it->tab == p.tab) {
                const auto& s = tab->sections;
                if (std::find(s.begin(), s.end(), it->section) <= std::find(s.begin(), s.end(), p.section)) at = it + 1;
            }
        pages_.insert(at, std::move(p));
    }
    if (!page_.empty() && !find_page(page_)) page_.clear();
}

void Manual::set_live(const std::string& name, std::function<std::vector<ManualEntry>()> f) {
    for (auto& [n, fn] : live_)
        if (n == name) { fn = std::move(f); return; }
    live_.push_back({name, std::move(f)});
}

std::vector<ManualEntry> Manual::live_rows(const ManualPage& p) const {
    if (p.live.empty()) return {};
    for (const auto& [n, fn] : live_)
        if (n == p.live && fn) return fn();
    return {};
}

const ManualPage* Manual::find_page(const std::string& id) const {
    for (const auto& p : pages_)
        if (p.id == id) return &p;
    return nullptr;
}

std::vector<const ManualPage*> Manual::tab_pages(const std::string& tab) const {
    std::vector<const ManualPage*> v;
    for (const auto& p : pages_)
        if (p.tab == tab && visible(p)) v.push_back(&p);
    return v;
}

std::vector<const ManualPage*> Manual::search(const std::string& words) const {
    std::vector<std::string> want;
    std::string w;
    for (char c : lower(words) + " ") {
        if (std::isalnum(static_cast<unsigned char>(c))) w += c;
        else if (!w.empty()) { want.push_back(w); w.clear(); }
    }
    std::vector<const ManualPage*> v;
    if (want.empty()) return v;
    for (const auto& p : pages_) {
        if (!visible(p)) continue;
        std::string all = p.title + " " + p.section + " " + p.pic.caption + " " + p.clip.caption;
        for (const auto& s : p.basics) all += " " + s;
        for (const auto& s : p.depth) all += " " + s;
        for (const auto& s : p.words) all += " " + s;
        all = lower(all);
        bool ok = true;
        for (const auto& x : want) ok = ok && all.find(x) != std::string::npos;
        if (ok) v.push_back(&p);
    }
    // Title hits first.
    std::stable_sort(v.begin(), v.end(), [&](const ManualPage* a, const ManualPage* b) {
        return (lower(a->title).find(want[0]) != std::string::npos) > (lower(b->title).find(want[0]) != std::string::npos);
    });
    return v;
}

std::vector<const ManualPage*> Manual::marked() const {
    std::vector<const ManualPage*> v;
    for (const auto& id : marks_)
        if (const ManualPage* p = find_page(id); p && visible(*p)) v.push_back(p);
    return v;
}

void Manual::open(const std::string& screen) {
    open_ = true;
    typing_ = false;
    big_ = -1;
    pressed_.clear();
    history_.clear();
    show_marked_ = false;
    find_.clear();
    // The page made for this screen; else the tab of the page we were on; else the first tab.
    for (const auto& p : pages_)
        if (visible(p) && std::find(p.screens.begin(), p.screens.end(), screen) != p.screens.end()) {
            tab_ = p.tab;
            page_ = p.id;
            return;
        }
    const ManualPage* cur = find_page(page_);
    if (cur && visible(*cur)) return;  // where we left off
    tab_ = tabs_.empty() ? "" : tabs_.front().id;
    page_.clear();
}

void Manual::open_page(const std::string& id) {
    open("");
    go_page(id, false);
}

void Manual::close() {
    open_ = false;
    typing_ = false;
    big_ = -1;
    pressed_.clear();
}

void Manual::go_page(const std::string& id, bool remember) {
    const ManualPage* p = find_page(id);
    if (!p || !visible(*p)) return;
    if (remember) history_.push_back({tab_, page_});
    if (history_.size() > 50) history_.erase(history_.begin());
    tab_ = p->tab;
    page_ = p->id;
    live_at_ = 0;
    live_back_.clear();
    live_back_.clear();
    show_marked_ = false;
    find_.clear();
    typing_ = false;
    big_ = -1;
}

void Manual::go_tab(const std::string& id, bool remember) {
    if (remember) history_.push_back({tab_, page_});
    tab_ = id;
    page_.clear();
    show_marked_ = false;
    find_.clear();
    typing_ = false;
    big_ = -1;
}

void Manual::turn(int by) {
    if (tabs_.empty()) return;
    if (page_.empty() || !find_.empty() || show_marked_) {  // a list longer than a spread steps through its rows first
        const bool listing = !find_.empty() || show_marked_;
        const int at = list_from();
        int shown = 0;
        list_spots(at, &shown);
        if (list_for_ != list_key()) list_back_.clear();
        if (by > 0 && at + shown < int(list_rows().size())) {
            list_back_.push_back(at);
            list_for_ = list_key();
            list_at_ = at + std::max(1, shown);
            big_ = -1;
            return;
        }
        if (by < 0 && at > 0) {
            list_at_ = list_back_.empty() ? 0 : list_back_.back();
            if (!list_back_.empty()) list_back_.pop_back();
            list_for_ = list_key();
            big_ = -1;
            return;
        }
        if (listing) return;  // results and marked pages stay where they are
        list_for_.clear();
    }
    if (find_.empty() && !show_marked_ && !page_.empty() && fonts_)  // a live page steps through its rows first
        if (const ManualPage* p = find_page(page_); p && !p->live.empty()) {
            const Layout L = layout_book(*p, *fonts_);
            if (by > 0 && live_at_ + L.live_shown < L.live_total) {
                live_back_.push_back(live_at_);
                live_at_ += std::max(1, L.live_shown);
                big_ = -1;
                return;
            }
            if (by < 0 && live_at_ > 0) {  // back to where the spread before started
                live_at_ = live_back_.empty() ? 0 : live_back_.back();
                if (!live_back_.empty()) live_back_.pop_back();
                big_ = -1;
                return;
            }
        }
    live_at_ = 0;
    live_back_.clear();
    show_marked_ = false;
    find_.clear();
    // The book's spreads in order: each tab's contents, then its pages.
    std::vector<std::pair<std::string, std::string>> seq;
    for (const auto& t : tabs_) {
        seq.push_back({t.id, ""});
        for (const auto* p : tab_pages(t.id)) seq.push_back({t.id, p->id});
    }
    if (seq.empty()) return;
    int at = 0;
    for (int i = 0; i < int(seq.size()); ++i)
        if (seq[size_t(i)].first == tab_ && seq[size_t(i)].second == page_) at = i;
    at = (at + by + int(seq.size())) % int(seq.size());
    tab_ = seq[size_t(at)].first;
    page_ = seq[size_t(at)].second;
    big_ = -1;
}

std::vector<const ManualPage*> Manual::list_rows() const {
    if (!find_.empty()) return search(find_);
    if (show_marked_) return marked();
    return tab_pages(tab_);
}

std::string Manual::list_title() const {
    if (!find_.empty()) {
        const size_t n = search(find_).size();
        return n == 0 ? "Nothing found" : n == 1 ? "Found on 1 page" : "Found on " + std::to_string(n) + " pages";
    }
    if (show_marked_) return marks_.empty() ? "No marked pages" : "Marked Pages";
    for (const auto& t : tabs_)
        if (t.id == tab_) return t.title;
    return "";
}

// ---- layout ----

namespace {
// Adds paragraphs as wrapped lines from y; returns the new y.
float add_text(std::vector<std::string> paras, const BitmapFont& f, float x, float y, float w, float lh,
               std::vector<std::pair<std::string, SDL_FPoint>>& out) {
    bool first = true;
    for (const auto& para : paras) {
        if (!first) y += kBodyGap;
        first = false;
        for (const auto& l : Fonts::wrap(f, para, int(w))) {
            out.push_back({l, {x, y}});
            y += lh;
        }
    }
    return y;
}
}  // namespace

Manual::Layout Manual::layout_book(const ManualPage& p, const Fonts& f) const {
    Layout L;
    L.limit = kBottom;
    const float lh = float(f.dialog.height()) + 1, th = float(f.tiny_black.height()) + 2;
    std::vector<std::pair<std::string, SDL_FPoint>> tmp;
    auto flush = [&](int font) {
        for (auto& [t, pt] : tmp) L.lines.push_back({t, pt.x, pt.y, font, ""});
        tmp.clear();
    };
    // Left page: title, BASICS, text, picture, caption.
    float y = kTop;
    for (const auto& l : Fonts::wrap(f.dialog, p.title, int(kPageW))) { L.lines.push_back({l, kLeftX, y, 0, ""}); y += lh; }
    y += 3;
    L.lines.push_back({"BASICS", kLeftX, y, 2, ""});
    y += th + 8;
    y = add_text(p.basics, f.dialog, kLeftX, y, kPageW, lh, tmp);
    flush(0);
    if (!p.pic.empty()) {
        y += 6;
        L.pic = {std::round(kLeftX + (kPageW - kPicW) / 2), y, kPicW, kPicH};
        y += kPicH + 3;
        y = add_text({p.pic.caption}, f.tiny_black, kLeftX, y, kPageW, th, tmp);
        flush(1);
    }
    L.bottom = y;
    // Right page: IN MORE DEPTH, text, clip, caption, See also.
    y = kTop;
    if (!p.depth.empty() || !p.clip.empty()) {
        L.lines.push_back({"IN MORE DEPTH", kRightX, y, 2, ""});
        y += th + 8;
        y = add_text(p.depth, f.dialog, kRightX, y, kPageW, lh, tmp);
        flush(0);
    }
    if (!p.clip.empty()) {
        y += 6;
        L.clip = {std::round(kRightX + (kPageW - kPicW) / 2), y, kPicW, kPicH};
        y += kPicH + 3;
        y = add_text({p.clip.caption}, f.tiny_black, kRightX, y, kPageW, th, tmp);
        flush(1);
    }
    if (!p.live.empty()) {  // rows from the game: picture, name, a line or two; the left page first (under Basics)
        const auto rows = live_rows(p);
        L.live_total = int(rows.size());
        const float see_room = p.see.empty() ? 0 : 2 * th + 10;
        size_t i = size_t(std::max(0, live_at_));
        auto place = [&](float x, float y, float limit) {
            for (; i < rows.size(); ++i) {
                if (y + kLiveRow > limit && L.live_shown > 0) break;
                const auto& r = rows[i];
                const float tx = r.face.empty() ? x : x + kLiveRow;
                if (!r.face.empty()) L.faces.push_back({r.face, {x, y, kLiveRow - 4, kLiveRow - 4}, r.face_frames});
                L.lines.push_back({f.dialog.fit(r.name, int(x + kPageW - tx)), tx, y, 0, ""});
                float ly = y + lh;
                for (size_t k = 0; k < r.lines.size() && k < 2; ++k, ly += th)
                    L.lines.push_back({f.tiny_black.fit(r.lines[k], int(x + kPageW - tx)), tx, ly, 1, ""});
                y += kLiveRow;
                ++L.live_shown;
            }
            return y;
        };
        if (p.pic.empty()) L.bottom = std::max(L.bottom, place(kLeftX, L.bottom + 10, L.limit));
        y = (p.depth.empty() && p.clip.empty()) ? kTop : y + 8;
        if (rows.empty()) {
            y = add_text({p.live_empty}, f.dialog, kRightX, y, kPageW, lh, tmp);
            flush(0);
        }
        y = place(kRightX, y, L.limit - see_room);
        if (L.live_total > L.live_shown) {
            const std::string more = std::to_string(live_at_ + 1) + "-" + std::to_string(live_at_ + L.live_shown) + " of " +
                                     std::to_string(L.live_total);
            L.lines.push_back({more, kRightX + kPageW - float(f.tiny_black.width(more)), kTop - th - 2, 1, ""});
        }
    }
    std::vector<std::string> see;
    for (const auto& s : p.see)
        if (const ManualPage* sp = find_page(s); sp && visible(*sp)) see.push_back(s);
    if (!see.empty()) {
        y += 8;
        float x = kRightX;
        L.lines.push_back({"See also:", x, y, 1, ""});
        x += float(f.tiny_black.width("See also:")) + 6;
        for (const auto& s : see) {
            const std::string t = find_page(s)->title;
            const float w = float(f.tiny_black.width(t));
            if (x + w > kRightX + kPageW) { x = kRightX + 12; y += th + 2; }
            L.lines.push_back({t, x, y, 1, "see:" + s});
            x += w + 10;
        }
        y += th;
    }
    L.bottom = std::max(L.bottom, y);
    L.over = L.bottom > L.limit;
    return L;
}

bool Manual::fits(const Fonts& f, std::string* why) const {
    Manual m = *this;  // with every page unlocked, so See also lines count
    m.unlocked_ = [](const std::string&) { return true; };
    std::string over;  // every page that does not fit, so one run names them all
    for (const auto& p : pages_)
        if (m.layout_book(p, f).over) over += (over.empty() ? "" : ", ") + p.id;
    if (!over.empty()) { if (why) *why = over; return false; }
    // A tab's contents may run over several spreads (TURN PAGE goes through them), so they need no check here.
    return true;
}

// ---- spots and input ----

std::string Manual::list_key() const {
    return tab_ + "|" + find_ + "|" + (show_marked_ ? "m" : "");
}

// List rows from row `from`: left page then right page, section headings take a row and a half (and come again at
// the top of a spread that goes on with a section). shown: how many rows fit.
std::vector<Manual::Spot> Manual::list_spots(int from, int* shown) const {
    std::vector<Spot> out;
    const bool listing = !find_.empty() || show_marked_;
    const auto rows = list_rows();
    float y = kTop + 26, x = kLeftX;
    std::string sec;
    for (size_t i = size_t(std::max(0, from)); i < rows.size(); ++i) {
        const ManualPage* p = rows[i];
        if (!listing && p->section != sec) {
            sec = p->section;
            y += kRow * 1.5f;
        }
        if (y + kRow > kBottom) {
            if (x == kRightX) break;
            x = kRightX;
            y = kTop + (listing ? 26 : 0);
            if (!listing) y += kRow * 1.5f;
        }
        out.push_back({"page:" + p->id, {x, y, kPageW, kRow}});
        y += kRow;
    }
    if (shown) *shown = int(out.size());
    return out;
}

std::vector<Manual::Spot> Manual::spots() const {
    std::vector<Spot> out;
    if (!open_) return out;
    if (big_ >= 0) { out.push_back({"big", {0, 0, 640, 480}}); return out; }
    const bool listing = !find_.empty() || show_marked_;
    {
        out.push_back({"close", kClose});
        int li = 0, ri = 0;
        for (const auto& t : tabs_) {
            const float y = kTabY[t.left ? li++ : ri++];
            out.push_back({"tab:" + t.id, {t.left ? 16.0f : 590.0f, y, kTabW, kTabH}});
        }
        if (!listing) { out.push_back({"prev", kPrev}); out.push_back({"next", kNext}); }
        out.push_back({"find", kFindBox});
        if (!history_.empty()) out.push_back({"back", kBackBox});
        if (!page_.empty() && !listing) out.push_back({"mark", kMarkBox});
        else if (!marks_.empty() && !show_marked_) out.push_back({"marked", kMarkBox});
        if (page_.empty() || listing) {
            for (auto& sp : list_spots(list_from(), nullptr)) out.push_back(std::move(sp));
            if (listing && list_spots(0, nullptr).size() < list_rows().size()) {  // long results: TURN PAGE steps through them
                out.push_back({"prev", kPrev});
                out.push_back({"next", kNext});
            }
        } else if (fonts_) {
            if (const ManualPage* p = find_page(page_)) {
                Layout L = layout_book(*p, *fonts_);
                if (L.pic.w > 0) out.push_back({"pic", L.pic});
                if (L.clip.w > 0) out.push_back({"clip", L.clip});
                for (const auto& l : L.lines)
                    if (!l.link.empty())
                        out.push_back({l.link, {l.x, l.y, float(fonts_->tiny_black.width(l.text)), float(fonts_->tiny_black.height()) + 2}});
            }
        }
    }
    return out;
}

void Manual::mouse_down(float x, float y) {
    pressed_.clear();
    for (const auto& s : spots())
        if (inside(s.rect, x, y)) pressed_ = s.id;
}

std::string Manual::mouse_up(float x, float y) {
    std::string hit;
    for (const auto& s : spots())
        if (inside(s.rect, x, y)) hit = s.id;
    const std::string was = pressed_;
    pressed_.clear();
    if (hit.empty() || hit != was) {
        if (typing_ && hit != "find") typing_ = false;
        return {};
    }
    return choose(hit);
}

std::string Manual::choose(const std::string& id) {
    if (id == "big") { big_ = -1; return "big"; }
    if (id == "close") { close(); return "close"; }
    if (id == "find") { typing_ = true; return "find"; }
    if (typing_) typing_ = false;
    if (id == "prev") { turn(-1); return "turn"; }
    if (id == "next") { turn(1); return "turn"; }
    if (id == "pic") { big_ = 0; return "big"; }
    if (id == "clip") { big_ = 1; return "big"; }
    if (id == "marked") { history_.push_back({tab_, page_}); show_marked_ = true; find_.clear(); return "turn"; }
    if (id == "back") {
        if (history_.empty()) return {};
        auto [t, p] = history_.back();
        history_.pop_back();
        tab_ = t;
        page_ = p;
        show_marked_ = false;
        find_.clear();
            return "turn";
    }
    if (id == "mark") {
        if (page_.empty()) return {};
        auto it = std::find(marks_.begin(), marks_.end(), page_);
        if (it != marks_.end()) marks_.erase(it);
        else marks_.push_back(page_);
        return "mark";
    }
    if (auto t = id_after(id, "tab:"); !t.empty()) {
        go_tab(t);
        return "turn";
    }
    if (auto p = id_after(id, "page:"); !p.empty()) {
        go_page(p);
        return "turn";
    }
    if (auto p = id_after(id, "see:"); !p.empty()) { go_page(p); return "turn"; }
    return {};
}

std::string Manual::key(SDL_Keycode k) {
    if (!open_) return {};
    if (big_ >= 0) { if (k == SDLK_ESCAPE || k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) big_ = -1; return "big"; }
    if (typing_) {
        if (k == SDLK_BACKSPACE) { if (!find_.empty()) find_.pop_back(); return "find"; }
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { typing_ = false; return "find"; }
        if (k == SDLK_ESCAPE) { typing_ = false; find_.clear(); return "find"; }
        return "find";  // letters come as text
    }
    switch (k) {
        case SDLK_ESCAPE:
            if (!find_.empty() || show_marked_) { find_.clear(); show_marked_ = false; return "turn"; }
            close();
            return "close";
        case SDLK_LEFT: case SDLK_PAGEUP:
            turn(-1); return "turn";
        case SDLK_RIGHT: case SDLK_PAGEDOWN:
            turn(1); return "turn";
        case SDLK_BACKSPACE: return choose("back");
        case SDLK_SLASH: typing_ = true; return "find";
        case SDLK_F: if (SDL_GetModState() & SDL_KMOD_CTRL) { typing_ = true; return "find"; } return {};
        default: return {};
    }
}

void Manual::text(const std::string& utf8) {
    if (!typing_) return;
    for (char c : utf8) {
        if (c == '/' && find_.empty()) continue;  // the key that opened the box
        if (std::isprint(static_cast<unsigned char>(c)) && find_.size() < 24) find_ += c;
    }
}

void Manual::wheel(float dy) {
    if (!open_ || big_ >= 0) return;
    if (dy != 0 && find_.empty() && !show_marked_) turn(dy > 0 ? -1 : 1);
}

// ---- drawing ----

SDL_FRect Manual::bare_spot(const std::string& id) {
    return id == "close" ? kClose : id == "prev" ? kPrev : id == "next" ? kNext : SDL_FRect{};
}

void Manual::draw(Draw2D& d, const Fonts& f, uint64_t now) const {
    if (!open_) return;
    BitmapFont::audit_cover({-400, -100, 1440, 680});  // the manual fills the screen
    const SDL_Color ink{40, 30, 10, 255}, gold{214, 165, 33, 255};
    auto tag = [&](const std::string& t, float x, float y) {
        const float w = float(f.tiny_white.width(t)) + 10, h = float(f.tiny_white.height()) + 4;
        d.fill_rect({x, y, w, h}, {45, 45, 45, 255});
        f.tiny_white.draw(d, t, x + 5, y + 2);
    };
    auto box = [&](SDL_FRect r, const std::string& t, bool on) {  // the Catalog's Find box look
        d.fill_rect(r, gold);
        d.fill_rect({r.x + 1, r.y + 1, r.w - 2, r.h - 2}, on ? SDL_Color{60, 46, 8, 255} : SDL_Color{0, 0, 0, 230});
        f.tiny_white.draw(d, f.tiny_white.fit(t, int(r.w) - 8), r.x + 4, std::round(r.y + (r.h - float(f.tiny_white.height())) / 2));
    };
    auto media = [&](const ManualMedia& m, SDL_FRect r) {
        d.fill_rect({r.x - 2, r.y - 2, r.w + 4, r.h + 4}, {30, 30, 30, 255});
        const bool on_disk = !m.file.empty() && (m.file[0] == '/' || (m.file.size() > 2 && m.file[1] == ':'));  // a player's picture
        const bool ok = m.frames > 0 ? d.draw_file(pack_root_ + "/" + m.frame_path(now), r)
                        : on_disk    ? d.draw_file(m.file, r)
                                     : d.draw_fit(m.file, r.x, r.y, r.w, r.h);
        if (!ok) d.fill_rect(r, {77, 74, 77, 255});
        for (const auto& c : m.callouts) {
            const float cx = r.x + c.x * r.w, cy = r.y + c.y * r.h;
            const std::string n = std::to_string(c.n);
            const float w = std::max(11.0f, float(f.tiny_white.width(n)) + 6), h = float(f.tiny_white.height()) + 4;
            d.fill_rect({cx - w / 2 - 1, cy - h / 2 - 1, w + 2, h + 2}, gold);
            d.fill_rect({cx - w / 2, cy - h / 2, w, h}, {0, 0, 0, 255});
            f.tiny_white.draw(d, n, std::round(cx - float(f.tiny_white.width(n)) / 2), std::round(cy - float(f.tiny_white.height()) / 2));
        }
    };
    auto play_mark = [&](SDL_FRect r) {  // a little gold triangle in the corner: this one moves
        const float x = r.x + r.w - 13, y = r.y + 4;
        for (int i = 0; i < 9; ++i) d.fill_rect({x, y + float(i), float(i < 5 ? i + 1 : 9 - i), 1}, gold);
    };
    auto draw_lines = [&](const Layout& L) {
        for (const auto& l : L.lines) {
            if (l.font == 2) { tag(l.text, l.x, l.y); continue; }
            const BitmapFont& bf = l.font == 1 ? f.tiny_black : f.dialog;
            bf.draw(d, l.text, l.x, l.y);
            if (!l.link.empty()) d.fill_rect({l.x, l.y + float(bf.height()), float(bf.width(l.text)), 1}, ink);
        }
    };
    const ManualPage* p = find_page(page_);
    const bool listing = !find_.empty() || show_marked_;
    const auto sp = spots();

    {
        if (bare_) {
        } else if (d.layout.wide()) {  // the book stays its size in the middle, garage wall beside it (like the Catalog)
            Draw2D::RawScope raw(d);
            const float dx = d.layout.centre_dx(), w = float(d.layout.width());
            d.draw_wall({0, 0, dx, 480});
            d.draw_wall({dx + 640, 0, w - dx - 640, 480});
        }
        if (!bare_) {
            d.draw("gfx/Gfx24/catalog.png", 0, 0);
            d.draw_part("gfx/Gfx24/catalogup.png", {30, 428, 580, 24}, 30, 428);  // TURN PAGE arrows
            d.draw("manual/title.png", 466, 0);   // "Shop Manual" over "Catalog"
            d.draw(pressed_ == "close" ? "manual/closedn.png" : "manual/closeup.png", kClose.x, kClose.y);
            d.draw("manual/line.png", 5, 48);     // the screen line
        }
        int li = 0, ri = 0;
        for (const auto& t : tabs_) {
            const float y = kTabY[t.left ? li++ : ri++];
            const bool on = t.id == tab_ && !listing;
            SDL_FRect r{t.left ? 16.0f : 590.0f, y, kTabW, kTabH};
            if (on) { r.w += 3; if (!t.left) r.x -= 3; }
            const float k = on ? 1.0f : 0.82f;
            d.fill_rect(r, {40, 40, 40, 255});
            d.fill_rect({r.x + 1, r.y + 1, r.w - 2, r.h - 2}, {Uint8(t.color.r * k), Uint8(t.color.g * k), Uint8(t.color.b * k), 255});
            float ly = r.y + 6;
            const float step = std::min(13.0f, (kTabH - 10) / float(std::max<size_t>(1, t.label.size())));
            for (char c : t.label) {
                const std::string s(1, c);
                f.tiny_black.draw(d, s, std::round(r.x + (r.w - float(f.tiny_black.width(s))) / 2), std::round(ly));
                ly += step;
            }
        }
        if (page_.empty() || listing) {  // contents / results
            f.dialog.draw(d, list_title(), kLeftX, kTop);
            d.fill_rect({kLeftX, kTop + 19, kPageW, 1}, ink);
            std::string sec;
            for (const auto& s : sp) {
                auto id = id_after(s.id, "page:");
                if (id.empty()) continue;
                const ManualPage* q = find_page(id);
                if (!listing && q->section != sec) {
                    sec = q->section;
                    tag(sec, s.rect.x, s.rect.y - kRow * 1.5f + 6);
                }
                const bool m = std::find(marks_.begin(), marks_.end(), id) != marks_.end();
                const std::string t = f.dialog.fit(q->title, int(kPageW) - (m ? 14 : 0));
                f.dialog.draw(d, t, s.rect.x + (pressed_ == s.id ? 1.0f : 0.0f), s.rect.y + 1);
                if (m) d.fill_rect({s.rect.x + kPageW - 8, s.rect.y + 2, 6, 12}, {200, 40, 30, 255});  // a red ribbon
            }
        } else if (p) {
            const Layout L = layout_book(*p, f);
            draw_lines(L);
            if (L.pic.w > 0) media(p->pic, L.pic);
            if (L.clip.w > 0) { media(p->clip, L.clip); play_mark(L.clip); }
            for (const auto& [face, r, frames] : L.faces) {
                d.fill_rect({r.x - 1, r.y - 1, r.w + 2, r.h + 2}, {40, 34, 26, 255});
                float tw = 0, th = 0;
                SDL_Texture* t = frames > 1 ? d.image(face) : nullptr;
                if (t && SDL_GetTextureSize(t, &tw, &th) && th > 0) {  // a strip: one frame, turning a turn every 3 seconds
                    const int k = int((now / 120) % uint64_t(frames));
                    const float side = tw / float(frames);  // the strip has no hd copy: texture pixels = image pixels
                    d.draw_part_fit(face, {float(k) * side, 0, side, th}, r);
                } else {
                    d.draw_fit(face, r.x, r.y, r.w, r.h);
                }
            }
            if (std::find(marks_.begin(), marks_.end(), p->id) != marks_.end())
                d.fill_rect({kRightX + kPageW - 10, 100, 8, 22}, {200, 40, 30, 255});  // ribbon on a marked page
        }
        // Page count: tab, then n / total.
        if (!listing) {
            const auto v = tab_pages(tab_);
            int at = 0;
            for (int i = 0; i < int(v.size()); ++i) if (v[size_t(i)]->id == page_) at = i + 1;
            std::string pg = list_title() + "  " + std::to_string(at) + " / " + std::to_string(v.size());
            if (at == 0) pg = list_title();
            f.tiny_black.draw(d, pg, 320 - float(f.tiny_black.width(pg)) / 2, 440);
        }
        const bool blink = typing_ && (now / 500) % 2 == 0;
        box(kFindBox, find_.empty() && !typing_ ? "Find" : find_ + (blink ? "_" : ""), typing_);
        for (const auto& s : sp) {
            if (s.id == "back") box(s.rect, "Back", pressed_ == "back");
            if (s.id == "mark") box(s.rect, std::find(marks_.begin(), marks_.end(), page_) != marks_.end() ? "Unmark Page" : "Mark Page", pressed_ == "mark");
            if (s.id == "marked") box(s.rect, "Marked Pages", pressed_ == "marked");
        }
    }
    if (big_ >= 0 && p) {  // the picture or clip shown large over everything
        const ManualMedia& m = big_ == 0 ? p->pic : p->clip;
        {
            Draw2D::RawScope raw(d);  // dim the whole canvas, wide or not
            d.fill_rect({0, 0, float(d.layout.width()), 480}, {0, 0, 0, 170});
        }
        media(m, kBig);
        if (!m.caption.empty())
            f.tiny_white.draw(d, f.tiny_white.fit(m.caption, int(kBig.w)), std::round(320 - float(f.tiny_white.width(f.tiny_white.fit(m.caption, int(kBig.w)))) / 2), kBig.y + kBig.h + 8);
    }
}

}  // namespace gh
