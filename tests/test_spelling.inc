// American spelling (Fett, 2026-12-13): every word the player reads is American English. american-spelling: skip-file
// The pack's text (part names, jobs, talk, Manual, decals, kinds...) and the Changes list must have no British
// spellings left. Only the original game's own text is let off: the tutorial's GREY, which Enhanced shows as GRAY
// (gh::american_spelling), and the original scenes' file names. To fix a hit: python3 -I tools/american.py <repo> --apply
#include <filesystem>
#include <fstream>
#include <regex>

#include "changes.h"

namespace {
const std::regex& british_words() {
    static const std::regex rx(
        R"((^|[^A-Za-z0-9_])(tyres?|colours?|coloured|colourful|recolour\w*|grey|greys|greyed|greyer|centre|centres|centred|aluminium|licen[cs]e|favourite|favourites|bonnets?|windscreens?|silencers?|mudguards?|tarmac|kerbs?|fibreglass|fibre|mouldings?|moulded|mould|metres?|litres?|labour|behaviour|neighbours?|rumours?|cancelled|cancelling|remodelled|remodelling|modelled|modelling|louvres?|louvred|stabilisers?|number plates?|tail tid(y|ies))([^A-Za-z0-9_]|$))",
        std::regex::icase);
    return rx;
}
std::string british_hit(const std::string& text) {
    std::smatch m;
    if (!std::regex_search(text, m, british_words())) return "";
    // "license" is American: only "licence" counts
    const std::string w = m[2].str();
    if (w.size() == 7 && (w[5] == 's' || w[5] == 'S')) {
        const auto at = size_t(m.position(2)) + w.size();
        return british_hit(text.substr(at));
    }
    return w;
}
}  // namespace

TEST(spelling_american_in_the_pack) {
    namespace fs = std::filesystem;
    const fs::path root = gh::u8path(assets_dir());
    std::error_code ec;
    if (!fs::is_directory(root, ec)) { CHECK(false); return; }
    int files = 0, hits = 0;
    for (auto it = fs::recursive_directory_iterator(root, ec); it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (ec) break;
        const fs::path& p = it->path();
        const std::string rel = gh::u8str(fs::relative(p, root, ec));
        if (rel.rfind("scenes", 0) == 0 || rel.rfind("jobs/tutorial", 0) == 0 || rel == "MANIFEST.txt") continue;  // the original's own text and file names
        const std::string ext = p.extension().string();
        if (!it->is_regular_file(ec) || (ext != ".json" && ext != ".txt")) continue;
        std::ifstream f(p, std::ios::binary);
        std::string line;
        int n = 0;
        ++files;
        while (std::getline(f, line)) {
            ++n;
            const std::string w = british_hit(line);
            if (w.empty()) continue;
            if (++hits <= 20) std::printf("  British spelling \"%s\" in %s line %d\n", w.c_str(), rel.c_str(), n);
        }
    }
    CHECK(files > 50);
    CHECK(hits == 0);
}

TEST(spelling_american_in_changes) {
    for (const auto& c : gh::changes()) {
        const std::string w = british_hit(std::string(c.name) + " " + c.about);
        if (!w.empty()) std::printf("  British spelling \"%s\" in Changes entry %s\n", w.c_str(), c.name);
        CHECK(w.empty());
    }
}

TEST(spelling_original_text_in_enhanced) {
    CHECK(gh::american_spelling("fix any parts that have GREY, RED, or YELLOW condition color.") ==
          "fix any parts that have GRAY, RED, or YELLOW condition color.");
    CHECK(gh::american_spelling("Grey tyres, colour and centre; greyhound fltyre_x") == "Gray tires, color and center; greyhound fltyre_x");
    CHECK(gh::american_spelling("") == "");
}

TEST(spelling_old_saves_still_load) {  // saves, settings and vehicle types written before the American spelling
    gh::Settings s;
    s.workshop = "grey";
    CHECK(gh::Settings::parse(s.to_text()).workshop == "gray");
    gh::Mechanic m;
    m.name = "Old";
    auto j = m.to_json();
    j["stats"] = {{"colour:3", 2}, {"color:4", 1}};
    auto back = gh::Mechanic::from_json(j);
    CHECK(back && back->stats.count("color:3") && back->stats.at("color:3") == 2 && !back->stats.count("colour:3"));
    gh::KindProfile k;
    std::string err;
    CHECK(gh::kind_profile_from_json({{"id", "atv"}, {"label", "ATV"}, {"noun", "quad"}, {"share", 0.1}, {"tyres", "quad"},
                                      {"labour", {1.5, 1.5, 1.5, 1.5, 2.5}}, {"size", "small"}, {"length", 130}},
                                     k, err));
    CHECK(k.tires == "quad" && k.labor[4] == 2.5f);
}
