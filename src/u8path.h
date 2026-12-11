// Paths are kept as UTF-8 std::string everywhere in the game (SDL hands us UTF-8: argv, base path, pref path).
// std::filesystem reads a plain std::string in the system code page on Windows, which mangles any non-ASCII
// folder name (a user called "José", OneDrive folders in other languages). These two always go through UTF-8.
#pragma once
#include <filesystem>
#include <string>
#include <string_view>

namespace gh {
inline std::filesystem::path u8path(std::string_view s) {
    return std::filesystem::path(std::u8string(s.begin(), s.end()));
}
inline std::string u8str(const std::filesystem::path& p) {
    std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}
}  // namespace gh
