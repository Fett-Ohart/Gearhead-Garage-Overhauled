// Online check for the updater that ships in the game folder (Update.exe / Update.sh): asks GitHub Releases which
// versions are newer than the game, downloads their .ghpatch files and plans the order to apply them.
// Downloads use the curl program (built into Windows 10 1803+ and every common Linux), so the updater needs no TLS
// library of its own. Nothing about the player is sent: one anonymous request to the GitHub API, then the files.
#pragma once
#include <atomic>
#include <string>
#include <vector>

#include "patch.h"

namespace ghp {

struct Release {
    std::string version;   // "1.2" (tag without the leading v)
    std::string url;       // the .ghpatch asset
    uint64_t size = 0;
    std::string body;      // release text (only used if a patch has no notes)
};

int vercmp(const std::string& a, const std::string& b);  // <0, 0, >0 by numbers: 1.10 > 1.9

// GitHub's release list for owner/name, newest last, only releases with a .ghpatch file. env GHP_TEST_API_URL
// replaces the API address (tests point it at a file:// JSON).
bool fetch_releases(const std::string& repo, std::vector<Release>& out, std::string& err);
bool download(const std::string& url, const fs::path& dst, uint64_t size, std::atomic<double>* frac, std::string& err);

struct Plan {
    std::vector<Payload> chain;  // patches to apply in this order
    std::string to;              // version at the end
    std::string notes;           // every step's notes, newest first
};
// Downloads what's needed into <game>/backups/downloads and works out the order. frac goes 0..1 while downloading.
// Returns false with err on a network/file problem; an empty chain means the game is already the newest.
bool plan_online(const std::string& repo, const fs::path& game, const std::string& have, Plan& plan,
                 std::atomic<double>* frac, std::string& err);

}  // namespace ghp
