// Tooltips (Enhanced, Settings > Tooltips, off by default): when the pointer rests on a button or tool, a
// small box with its name, one line on what it does and its key. Same box as the part hover info (black,
// edged in the game's button yellow). Texts come from the pack (manual/tooltips.json):
//   { "<screen>": { "<button id>": {"name": "...", "line": "...", "key": "<shortcut id>"} }, "*": {...} }
// "*" holds tips for buttons found on any screen. The key is looked up in the player's Keys page.
#pragma once
#include <SDL3/SDL.h>

#include <map>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace gh {

struct Tip {
    std::string name, line, key;  // key: a shortcut id from keys.h, or ""
};

class Tooltips {
public:
    bool load(const nlohmann::json& j, std::string* why = nullptr);
    const Tip* find(const std::string& screen, const std::string& id) const;  // screen's own first, then "*"
    size_t size() const;
    const std::map<std::string, std::map<std::string, Tip>>& all() const { return tips_; }

    // Hover timing: call every frame with what is under the pointer ("" = nothing). shown() is true once
    // the same thing has been under it for kDelayMs.
    static constexpr Uint64 kDelayMs = 600;
    void hover(const std::string& screen, const std::string& id, Uint64 now_ms);
    const Tip* shown(Uint64 now_ms) const;
    const std::string& hovered() const { return id_; }

private:
    std::map<std::string, std::map<std::string, Tip>> tips_;
    std::string screen_, id_;
    Uint64 since_ = 0;
};

}  // namespace gh
