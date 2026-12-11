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

    static constexpr int kBinRows = 6;

    // A click on a fitted part in the 3D view. Takes it off into the bin when the tab and the order allow.
    bool click_part(Auto& car, int part_id);
    // A click on bin row `row` (0 = top row shown). Puts that part back on the car when it fits.
    bool click_bin(Auto& car, int row);
    void scroll(int rows);
    // Text of bin row `row` (empty when there is none).
    std::string bin_label(const Auto& car, int row) const;

private:
    static std::string names(const Auto& car, const std::vector<int>& ids);
};

}  // namespace gh
