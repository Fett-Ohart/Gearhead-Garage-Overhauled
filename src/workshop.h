// Workshop rules (workshop.cpp in the original): taking parts off the car into the parts bin and putting
// them back, one workshop tab (engine, body, running gear) at a time.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "autocar.h"

namespace gh {

class Workshop {
public:
    // 0 = Complete (look only), else the Region of the tab.
    int tab = 0;
    std::vector<FittedPart> bin;   // parts taken off, newest last
    int bin_scroll = 0;            // first bin row shown
    std::string status;            // one line of feedback under the 3D view
    std::string error;             // set by a refused click: the original's "Assembly Error!" box text (0x460b74)
    bool wrench = false;           // Impact Wrench picked up: clicks take bolts out / put them in
    bool show_condition = false;   // parts drawn in their condition colour

    static constexpr int kBinRows = 6;

    // A click on a fitted part in the 3D view. Takes it off into the bin when the tab and the order allow.
    bool click_part(Auto& car, int part_id);
    // A click on bin row `row` (0 = top row shown). Puts that part back on the car when it fits.
    bool click_bin(Auto& car, int row);
    void scroll(int rows);
    // Impact Wrench on bolt `bolt` of a fitted part: takes it out, or puts it back in.
    bool click_bolt(Auto& car, int part_id, int bolt);
    // Takes bin row `row` out of the bin (repaired, scrapped or sold elsewhere). Returns the part.
    std::optional<FittedPart> take_from_bin(int row);
    FittedPart* bin_part(int row);
    // A part on the car whose bolts are (partly) in, so it can't come off yet.
    static bool bolted_in(const Auto& car, const FittedPart& f);
    // The original's Assembly Error text for a refused attach / remove (0x460b74). `part` is the first part in the
    // way or still needed; worn_out = the "too messed up" case.
    static std::string assembly_error(FitCheck::Code code, const std::string& part, bool worn_out = false);
    // Condition colours for Show Condition: 0 grey, 1 red, 2 yellow, 3 green.
    static const float* condition_color(int condition);
    // Text of bin row `row` (empty when there is none).
    std::string bin_label(const Auto& car, int row) const;

private:
    static std::string names(const Auto& car, const std::vector<int>& ids);
};

}  // namespace gh
