#include "office.h"

#include <algorithm>

#include "shopplans.h"

namespace gh::office {

namespace {
nlohmann::json& state(Mechanic& m) {
    if (!m.office.is_object()) m.office = nlohmann::json::object();
    return m.office;
}
template <class T>
T get(const Mechanic& m, const char* key, T dflt) {
    if (!m.office.is_object() || !m.office.contains(key)) return dflt;
    try { return m.office.at(key).get<T>(); } catch (...) { return dflt; }
}
}  // namespace

bool has_pc(const Mechanic& m) { return plans::has(m, "office_pc"); }

std::vector<Mail> inbox(const Mechanic& m) {
    std::vector<Mail> v;
    if (!m.office.is_object() || !m.office.contains("mail") || !m.office["mail"].is_array()) return v;
    for (const auto& j : m.office["mail"]) {
        if (!j.is_object()) continue;
        v.push_back({j.value("day", 0), j.value("from", std::string()), j.value("subject", std::string()), j.value("body", std::string()), j.value("read", false)});
    }
    return v;
}

void mail(Mechanic& m, int day, const std::string& from, const std::string& subject, const std::string& body) {
    auto& s = state(m);
    if (!s.contains("mail") || !s["mail"].is_array()) s["mail"] = nlohmann::json::array();
    auto& a = s["mail"];
    a.push_back({{"day", day}, {"from", from}, {"subject", subject}, {"body", body}, {"read", false}});
    while (a.size() > size_t(kMailKeep)) a.erase(a.begin());
}

int unread(const Mechanic& m) {
    int n = 0;
    for (const auto& x : inbox(m)) n += x.read ? 0 : 1;
    return n;
}

void mark_read(Mechanic& m, int index) {
    auto& s = state(m);
    if (s.contains("mail") && s["mail"].is_array() && index >= 0 && index < int(s["mail"].size())) s["mail"][size_t(index)]["read"] = true;
}

void remove_mail(Mechanic& m, int index) {
    auto& s = state(m);
    if (s.contains("mail") && s["mail"].is_array() && index >= 0 && index < int(s["mail"].size())) s["mail"].erase(size_t(index));
}

std::string subject_of(const std::string& line) {
    std::string s = line.substr(0, line.find_first_of(".!?"));
    if (s.size() > 34) {
        s = s.substr(0, 34);
        if (const size_t sp = s.find_last_of(' '); sp != std::string::npos && sp > 12) s = s.substr(0, sp);
        s += "...";
    }
    return s;
}

void welcome(Mechanic& m, int day) {
    mail(m, day, "Bits and Bytes Computers", "Your new office PC",
         "Thanks for shopping with us! Your PC is set up in the shop office.\n"
         "Help Wanted: replies to your ad, ready to hire.\nLedger: the In and Out sheet, week by week.\n"
         "Auctions: next sale's listings. Watch a lot to put it on the block first.\nInbox: shop news lands here.\n"
         "Control Panel: wallpaper, colors and the clock. Enjoy!");
}

std::string wallpaper(const Mechanic& m) { return get<std::string>(m, "wallpaper", "plain"); }
void set_wallpaper(Mechanic& m, const std::string& id) { state(m)["wallpaper"] = id; }

const std::vector<DeskColor>& desk_colors() {
    static const std::vector<DeskColor> v = {
        {"Teal", 0, 128, 128}, {"Navy", 16, 32, 96}, {"Plum", 96, 40, 96}, {"Forest", 32, 88, 48},
        {"Brick", 136, 48, 32}, {"Slate", 72, 80, 96}, {"Mustard", 176, 136, 32}, {"Black", 16, 16, 16},
    };
    return v;
}
int desk_color(const Mechanic& m) { return std::clamp(get<int>(m, "color", 0), 0, int(desk_colors().size()) - 1); }
void set_desk_color(Mechanic& m, int i) { state(m)["color"] = std::clamp(i, 0, int(desk_colors().size()) - 1); }

bool clock24(const Mechanic& m) { return get<bool>(m, "clock24", false); }
bool trails(const Mechanic& m) { return get<bool>(m, "trails", false); }
bool news_popups(const Mechanic& m) { return get<bool>(m, "popups", false); }
void set_flag(Mechanic& m, const char* key, bool on) { state(m)[key] = on; }

const std::vector<std::string>& screensavers() {
    static const std::vector<std::string> v = {"off", "stars", "wrenches", "pipes"};
    return v;
}
std::string screensaver(const Mechanic& m) {
    const std::string s = get<std::string>(m, "saver", std::string("stars"));
    const auto& v = screensavers();
    return std::find(v.begin(), v.end(), s) == v.end() ? std::string("stars") : s;
}
void set_screensaver(Mechanic& m, const std::string& id) { state(m)["saver"] = id; }

Listing listing(const Mechanic& m) {
    Listing l;
    if (!m.office.is_object() || !m.office.contains("listing") || !m.office["listing"].is_object()) return l;
    const auto& j = m.office["listing"];
    l.sale = j.value("sale", 0);
    l.watch = j.value("watch", std::string());
    if (j.contains("lots") && j["lots"].is_array())
        for (const auto& f : j["lots"]) if (f.is_string()) l.lots.push_back(f.get<std::string>());
    return l;
}
void set_listing(Mechanic& m, const Listing& l) { state(m)["listing"] = {{"sale", l.sale}, {"lots", l.lots}, {"watch", l.watch}}; }
void clear_listing(Mechanic& m) { if (m.office.is_object()) m.office.erase("listing"); }

}  // namespace gh::office
