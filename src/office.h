// Enhanced shop growth Phase 4: the office computer (O1-O8, O11, O12). Until it's bought the shop runs on the
// landline and the local paper (the CREW plate); the PC is an early Shop Plans step ("office_pc"). Its desktop is
// our own late-90s look (no real OS): place icons, one window at a time, a taskbar with cash, the date and a clock.
// Programs: Help Wanted, Shop Plans, Ledger, Inbox, Auction listings, Control Panel. State lives in Mechanic.office.
#pragma once

#include <string>
#include <vector>

#include "mechanic.h"

namespace gh::office {

constexpr int kPcPrice = 1500;
constexpr int kMailKeep = 40;

bool has_pc(const Mechanic& m);

// Inbox (O5): newest last.
struct Mail {
    int day = 0;
    std::string from, subject, body;
    bool read = false;
};
std::vector<Mail> inbox(const Mechanic& m);
void mail(Mechanic& m, int day, const std::string& from, const std::string& subject, const std::string& body);
int unread(const Mechanic& m);
void mark_read(Mechanic& m, int index);   // index into inbox()
void remove_mail(Mechanic& m, int index);
// A short subject for a news line: its first words, cut at about 34 letters.
std::string subject_of(const std::string& line);
// The mail that comes with the computer.
void welcome(Mechanic& m, int day);

// Control Panel (O11).
std::string wallpaper(const Mechanic& m);   // a wallpaper id (wallpaper.h) or "photo:<file name>"
void set_wallpaper(Mechanic& m, const std::string& id);
int desk_color(const Mechanic& m);          // index into desk_colors()
void set_desk_color(Mechanic& m, int i);
struct DeskColor { const char* name; unsigned char r, g, b; };
const std::vector<DeskColor>& desk_colors();
bool clock24(const Mechanic& m);
bool trails(const Mechanic& m);             // mouse trails on the desktop
bool news_popups(const Mechanic& m);        // shop news also pops up (default off: it goes to the Inbox)
void set_flag(Mechanic& m, const char* key, bool on);   // "clock24", "trails", "popups"
// U11: the screensaver after a minute with no mouse: "off", "stars" (the default), "wrenches" or "pipes".
const std::vector<std::string>& screensavers();
std::string screensaver(const Mechanic& m);
void set_screensaver(Mechanic& m, const std::string& id);

// Auction listings (O3): the next sale, written up ahead of time. sale is a SaleDay as an int; lots are folders.
struct Listing {
    int sale = 0;
    std::vector<std::string> lots;
    std::string watch;  // a watched lot goes on the block first
    bool empty() const { return lots.empty(); }
};
Listing listing(const Mechanic& m);
void set_listing(Mechanic& m, const Listing& l);
void clear_listing(Mechanic& m);

}  // namespace gh::office
