// Everything this rebuild changes in or adds to the original game, shown in the settings panel's Changes
// list. KEEP THIS LIST UP TO DATE: every new feature, fix or change to how the original plays gets a line
// here, newest first within its group. No apostrophes: the sign-in font has none.
//
// One switch (Settings::original_game) puts every "switched" change back to how the original game did it.
// "Added" entries are extras the original didn't have (they don't change how it plays) and stay available.
#pragma once
#include <string>
#include <vector>

namespace gh {

struct Change {
    const char* name;   // short, for the list
    const char* about;  // a sentence or two, shown under the list when picked
    bool switched;      // true: the Original switch turns it off
};

const std::vector<Change>& changes();

// Enhanced: the original's few British spellings in American spelling ("GREY" -> "GRAY" in the tutorial), whole
// words only, keeping capitals. The Original switch shows the old text untouched (callers skip this).
std::string american_spelling(std::string text);

// Player text helpers. counted(1, "part") = "1 part", counted(3, "part") = "3 parts" (many: a plural that isn't
// one + "s"). a_or_an("Oil Pan") = "an". fix_articles turns each "a " before a vowel sound into "an " ("a Air
// Filter" -> "an Air Filter"; "a one", "a uni...", "a use..." stay).
std::string counted(long long n, const std::string& one, const std::string& many = "");
std::string a_or_an(const std::string& word);
void fix_articles(std::string& s);

// The game's name: "Gearhead Garage: Overhauled" for this rebuild, plain "Gearhead Garage" under the Original switch
// (window title, sign-in title).
const char* game_title(bool original);

}  // namespace gh
