// The sign-in screen (SignIn/signin.cpp in the original): ten rows of mechanics, each with New and Delete
// buttons. New asks for a name, Delete asks first; clicking a filled row signs that mechanic in.
#pragma once

#include <optional>
#include <string>

#include "dialog.h"
#include "mechanic.h"
#include "ui.h"

namespace gh {

class SignIn {
public:
    static constexpr float kRowY0 = 162, kRowStep = 24, kRowHeight = 20;
    // Column left/right edges (FUN_004318d7): mechanic, skill, total time, cars, cash.
    static constexpr float kCols[5][2] = {{130, 303}, {308, 399}, {403, 478}, {483, 536}, {541, 629}};

    explicit SignIn(Roster& r) : roster_(r) {}
    // New on empty rows, Delete on filled ones.
    void update_buttons(Ui& ui) const;
    // Handles "new_mechanic:N" and "delete_mechanic:N" by opening the matching box; false for other actions.
    bool act(const std::string& action, Dialog& dlg) const;
    // Called with the box's answer. Returns the slot to sign in (after New), or -1.
    int answer(const Dialog& dlg, const std::string& button);
    // The filled row under the point, or -1.
    int row_at(float x, float y) const;

    struct Cells { std::string name, skill, time, cars, cash, title, rank; };  // rank: Enhanced rank and step (ranks.h)  // title: the newest Chapter 2 title, or ""
    std::optional<Cells> cells(int row) const;

private:
    Roster& roster_;
};

}  // namespace gh
