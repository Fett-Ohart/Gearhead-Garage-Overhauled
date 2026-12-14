#include "signin.h"

#include "ranks.h"

#include "skill.h"

namespace gh {

void SignIn::update_buttons(Ui& ui) const {
    for (int r = 0; r < Mechanic::kMaxSlots; ++r) {
        bool filled = roster_.at(r).has_value();
        if (Button* b = ui.find("new_mechanic_" + std::to_string(r))) b->disabled = filled;
        if (Button* b = ui.find("delete_mechanic_" + std::to_string(r))) b->disabled = !filled;
    }
}

namespace {
int row_of(const std::string& action, const char* prefix) {
    std::string p = prefix;
    if (action.rfind(p, 0) != 0) return -1;
    try {
        int r = std::stoi(action.substr(p.size()));
        return r >= 0 && r < Mechanic::kMaxSlots ? r : -1;
    } catch (...) {
        return -1;
    }
}
}  // namespace

bool SignIn::act(const std::string& action, Dialog& dlg) const {
    if (int r = row_of(action, "new_mechanic:"); r >= 0) {
        if (!roster_.at(r)) dlg = Dialog::input(Dialog::Style::signin, "Create New Mechanic", "Enter your name...",
                                                "new:" + std::to_string(r));
        return true;
    }
    if (int r = row_of(action, "delete_mechanic:"); r >= 0) {
        if (roster_.at(r))
            dlg = Dialog::confirm(Dialog::Style::signin, "Delete",
                                  "Are you sure you want to delete this mechanic forever?",
                                  "delete:" + std::to_string(r), "ok", "cancel");
        return true;
    }
    return false;
}

int SignIn::answer(const Dialog& dlg, const std::string& button) {
    if (button != "ok") return -1;
    if (int r = row_of(dlg.purpose(), "new:"); r >= 0) {
        Mechanic* m = roster_.create(r, dlg.typed());
        return m ? r : -1;
    }
    if (int r = row_of(dlg.purpose(), "delete:"); r >= 0) roster_.remove(r);
    return -1;
}

int SignIn::row_at(float x, float y) const {
    if (x < kCols[0][0] || x >= kCols[4][1] || y < kRowY0) return -1;
    int r = int((y - kRowY0) / kRowStep);
    if (r >= Mechanic::kMaxSlots || y - kRowY0 - float(r) * kRowStep >= kRowHeight) return -1;
    return roster_.at(r) ? r : -1;
}

std::optional<SignIn::Cells> SignIn::cells(int row) const {
    const auto& m = roster_.at(row);
    if (!m) return std::nullopt;
    return Cells{m->name, skill_level(m->skill).name, format_time(m->work_time), std::to_string(m->own_car_count()),
                 format_cash(m->cash), m->titles.empty() ? (m->owner ? std::string("Owner Mode") : std::string()) : title_on_show(*m),
                 ranks::name(*m)};
}

}  // namespace gh
