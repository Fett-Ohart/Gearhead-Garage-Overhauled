// Workshop rules (workshop.cpp in the original): taking parts off the car into the parts bin and putting
// them back, one workshop tab (engine, body, running gear) at a time.
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "autocar.h"

namespace gh {

class Auto;
struct PartDef;
struct FittedPart;
// Enhanced wheels and stance fit rule (stance.h) for putting part d (as p) on the car: "" fits, else why not.
std::string stance_fit_problem(const Auto& car, const PartDef& d, const FittedPart& p);
// Enhanced: why a stance kit can't come off (Huge tires still need its lift), or "".
std::string stance_remove_problem(const Auto& car, const PartDef& d);

class Workshop {
public:
    // 0 = Complete (look only), else the Region of the tab.
    int tab = 0;
    bool interior = false;         // Enhanced: the Body tab showing only the inside (the INTERIOR tab)
    std::vector<FittedPart> bin;   // parts taken off, newest last
    // Enhanced diagnose jobs (diagnose.h): told about every part as it comes off the car, before it goes in the bin
    // (a hidden fault shows its true condition); a status line it returns replaces "Removed ...".
    std::function<std::string(FittedPart&)> on_take;
    int bin_scroll = 0;            // first bin slot shown (a multiple of bin_cols)
    std::string status;            // one line of feedback under the 3D view
    std::string error;             // set by a refused click: the original's "Assembly Error!" box text (0x460b74)
    bool wrench = false;           // Impact Wrench picked up: clicks take bolts out / put them in
    bool show_condition = false;   // parts drawn in their condition color

    // The original's bin (0x41b43e): a 4 x 2 grid of slots, each showing its part in 3D; the arrows scroll a row.
    static constexpr int kBinColumns = 4, kBinRows = 8;  // the original's grid: kBinRows = slots shown
    // Enhanced wide Parts Bin: as many columns as fit (4 to 8, 2 rows); kBinMax slots at most.
    static constexpr int kBinMax = 16;
    int bin_cols = kBinColumns;
    int shown() const { return bin_cols * 2; }
    void set_columns(int cols);  // keeps the first part shown on screen

    // A click on a fitted part in the 3D view. Takes it off into the bin when the tab and the order allow.
    bool click_part(Auto& car, int part_id);
    // A click on bin row `row` (0 = top row shown). Puts that part back on the car when it fits.
    bool click_bin(Auto& car, int row);
    void scroll(int rows);  // grid rows of bin_cols slots
    // Impact Wrench on bolt `bolt` of a fitted part: takes it out, or puts it back in.
    bool click_bolt(Auto& car, int part_id, int bolt);
    // Takes bin row `row` out of the bin (repaired, scrapped or sold elsewhere). Returns the part.
    std::optional<FittedPart> take_from_bin(int row);
    // Enhanced Parts Bin sorting: 0 by name, 1 best condition first, 2 by tab (Engine, Body, Running Gear) then name.
    // Returns what it sorted by, for the status line.
    static constexpr int kSortModes = 3;
    const char* sort_bin(const Auto& car, int mode);
    FittedPart* bin_part(int row);
    // A part on the car whose bolts are (partly) in, so it can't come off yet.
    static bool bolted_in(const Auto& car, const FittedPart& f);
    // The original's Air Ratchet (0x41fada / 0x41fc1f / 0x41f8dd): with the wrench, a click on a part starts
    // taking its bolts out one by one; when the last is out the part comes off into the bin. A part put on from the
    // bin goes on loose and every bolt has to go in. While a ratchet job runs, only its part's bolts count.
    struct Ratchet {
        int mode = 0;          // 0 none, 1 taking bolts out, 2 putting bolts in
        int part = -1;         // the part being worked on
        uint32_t todo = 0;     // bolts still to turn
        FittedPart from_bin;   // mode 2: the part as it was in the bin (for canceling)
        int bin_index = -1;    // mode 2: where it was in the bin
    };
    Ratchet ratchet;
    enum class Start { refused, done, ratchet };  // refused: `error` says why; done: no bolts, finished at once
    Start start_remove(Auto& car, int part_id);
    Start start_attach(Auto& car, int row);
    // A bolt clicked during a ratchet job: -1 not one of the bolts to turn, 0 turned, 1 turned and the job is
    // finished (the part is in the bin / fully on).
    int ratchet_bolt(Auto& car, int bolt);
    void cancel_ratchet(Auto& car);  // taking off: bolts back in; putting on: the part goes back into the bin
    bool ratchet_on() const { return ratchet.mode != 0; }

    // The original's Assembly Error text for a refused attach / remove (0x460b74). `part` is the first part in the
    // way or still needed; worn_out = the "too messed up" case.
    static std::string assembly_error(FitCheck::Code code, const std::string& part, bool worn_out = false);
    // Condition colors for Show Condition: 0 gray, 1 red, 2 yellow, 3 green.
    static const float* condition_color(int condition);
    static bool colorblind;  // Enhanced setting: blue / yellow / orange / gray instead of green / yellow / red / gray
    // Text of bin row `row` (empty when there is none).
    std::string bin_label(const Auto& car, int row) const;

    // Overhauled "take those off too" (Fett, Dec 18): the parts that have to come off before part_id, in the order to
    // take them off (each part's own blockers first, chains included). Empty when nothing is in the way, or when
    // something in the chain can't come off (a loop, the Huge-tire lift rule).
    std::vector<int> removal_chain(const Auto& car, int part_id) const;
    // Takes a part off at once, bolts and all, into the Parts Bin (on_take runs). false if it can't come off now.
    bool take_off_now(Auto& car, int part_id);
    // The box's words for a chain: "The Door Panels come off with it. You'll need to put them back on later. Take
    // them off?"
    static std::string chain_question(const Auto& car, const std::vector<int>& chain);

    // Enhanced: a part in the way that the current tab hides (a car with an INTERIOR tab shows its inside only
    // there, and the Body tab leaves it out): where to find it, e.g. " They're on the INTERIOR tab." Empty otherwise.
    std::string other_tab_note(const Auto& car, int part_id) const;

private:
    static std::string names(const Auto& car, const std::vector<int>& ids);
};

}  // namespace gh
