#include <algorithm>
#include <cstring>
#include <sstream>
// Credits and Licenses page (gap check P6): every sound author and UI font must be credited.
// Fix a failure with: python3 -I tools/make_credits.py .
TEST(credits_page_lists_every_source) {
    namespace fs = std::filesystem;
    const fs::path src = gh::u8path(GH_SOURCE_DIR);
    auto man = nlohmann::json::parse(file_text(src / "data" / "manual" / "manual.json"), nullptr, false);
    CHECK(man.is_object());
    std::string text;
    if (man.is_object())
        for (const auto& p : man["pages"])
            if (p.value("id", "").rfind("credits", 0) == 0) {  // credits, credits_2, ...
                for (const char* k : {"basics", "depth"})
                    if (p.contains(k)) for (const auto& l : p[k]) text += l.get<std::string>() + "\n";
            }
    CHECK(!text.empty());
    auto squash = [](std::string s) { s.erase(std::remove(s.begin(), s.end(), ' '), s.end()); return s; };
    const std::string flat = squash(text);
    // sound authors: the Author column of every table in SOURCES.md
    std::istringstream md(file_text(src / "data" / "sound" / "SOURCES.md"));
    std::string line;
    int col = -1, authors = 0;
    while (std::getline(md, line)) {
        if (line.empty() || line[0] != '|') { col = -1; continue; }
        std::vector<std::string> cells;
        std::string cell;
        for (size_t i = 1; i < line.size(); ++i) {
            if (line[i] == '|') {
                auto a = cell.find_first_not_of(' '), b = cell.find_last_not_of(' ');
                cells.push_back(a == std::string::npos ? "" : cell.substr(a, b - a + 1));
                cell.clear();
            } else cell += line[i];
        }
        bool header = false;
        for (size_t i = 0; i < cells.size(); ++i) if (cells[i] == "Author") { col = int(i); header = true; }
        if (header || col < 0 || size_t(col) >= cells.size() || cells[size_t(col)].empty()) continue;
        if (cells[size_t(col)].find_first_not_of("-") == std::string::npos) continue;  // the |---| row
        ++authors;
        const bool there = text.find(cells[size_t(col)]) != std::string::npos;
        if (!there) std::printf("  credits: sound author %s is missing\n", cells[size_t(col)].c_str());
        CHECK(there);
    }
    CHECK(authors > 20);
    // fonts used by the UI styles
    for (const auto& e : fs::directory_iterator(src / "tools" / "skins" / "fonts")) {
        if (e.path().extension() != ".ttf") continue;
        std::string stem = e.path().stem().string();
        for (const char* tail : {"-Regular", "-Bold"})
            if (stem.size() > std::strlen(tail) && stem.compare(stem.size() - std::strlen(tail), std::string::npos, tail) == 0)
                stem.resize(stem.size() - std::strlen(tail));
        const bool there = flat.find(stem) != std::string::npos;
        if (!there) std::printf("  credits: font %s is missing\n", stem.c_str());
        CHECK(there);
    }
}
