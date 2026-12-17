#include "online.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <nlohmann/json.hpp>

namespace ghp {

int vercmp(const std::string& a, const std::string& b) {
    size_t i = 0, j = 0;
    while (i < a.size() || j < b.size()) {
        long x = 0, y = 0;
        while (i < a.size() && isdigit((unsigned char)a[i])) x = x * 10 + (a[i++] - '0');
        while (j < b.size() && isdigit((unsigned char)b[j])) y = y * 10 + (b[j++] - '0');
        if (x != y) return x < y ? -1 : 1;
        while (i < a.size() && !isdigit((unsigned char)a[i])) i++;
        while (j < b.size() && !isdigit((unsigned char)b[j])) j++;
    }
    return 0;
}

// Runs curl into a file. While it runs, frac follows the file size against `size` (if known).
static bool curl_to(const std::string& url, const fs::path& dst, uint64_t size, std::atomic<double>* frac, std::string& err) {
    std::error_code ec;
    fs::create_directories(dst.parent_path(), ec);
    fs::path part = dst;
    part += ".part";
    fs::remove(part, ec);
    std::string out = u8s(part);
    const char* args[] = {"curl", "-fsSL", "--retry", "2", "--connect-timeout", "15", "--speed-limit", "512", "--speed-time", "90",  // slow lines finish; a stalled one stops
                          "-H", "Accept: application/vnd.github+json", "-o", out.c_str(), url.c_str(), nullptr};
    SDL_PropertiesID pr = SDL_CreateProperties();
    SDL_SetPointerProperty(pr, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void*)args);
    SDL_SetBooleanProperty(pr, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);  // no console window on Windows
    SDL_Process* p = SDL_CreateProcessWithProperties(pr);
    SDL_DestroyProperties(pr);
    if (!p) { err = "The updater needs the curl program to go online (it comes with Windows 10 and Linux)."; return false; }
    int code = -1;
    while (!SDL_WaitProcess(p, false, &code)) {
        if (frac && size) {
            uint64_t have = fs::exists(part, ec) ? (uint64_t)fs::file_size(part, ec) : 0;
            *frac = std::min(1.0, (double)have / (double)size);
        }
        SDL_Delay(50);
    }
    SDL_DestroyProcess(p);
    if (code != 0) {
        fs::remove(part, ec);
        err = code == 6 || code == 7 || code == 28 ? "Can't reach GitHub. Check the internet connection and try again."
                                                   : "The download didn't work (curl error " + std::to_string(code) + "). Try again later.";
        return false;
    }
    fs::rename(part, dst, ec);
    if (ec) { err = "Can't save the download: " + ec.message(); return false; }
    if (frac) *frac = 1.0;
    return true;
}

bool download(const std::string& url, const fs::path& dst, uint64_t size, std::atomic<double>* frac, std::string& err) {
    std::error_code ec;
    if (size && fs::exists(dst, ec) && fs::file_size(dst, ec) == size) { if (frac) *frac = 1.0; return true; }  // kept from before
    return curl_to(url, dst, size, frac, err);
}

bool fetch_releases(const std::string& repo, std::vector<Release>& out, std::string& err) {
    const char* test = getenv("GHP_TEST_API_URL");
    std::string url = test ? test : "https://api.github.com/repos/" + repo + "/releases?per_page=100";
    fs::path tmp = fs::temp_directory_path() / u8("ghupdate-releases-" + std::to_string(SDL_GetTicksNS()) + ".json");
    if (!curl_to(url, tmp, 0, nullptr, err)) return false;
    std::ifstream f(tmp);
    nlohmann::json j = nlohmann::json::parse(f, nullptr, false);
    f.close();
    std::error_code ec;
    fs::remove(tmp, ec);
    if (j.is_discarded() || !j.is_array()) { err = "GitHub sent something unexpected. Try again later."; return false; }
    for (auto& r : j) {
        if (!r.is_object() || r.value("draft", false) || r.value("prerelease", false)) continue;
        Release rel;
        rel.version = r.value("tag_name", std::string());
        if (!rel.version.empty() && (rel.version[0] == 'v' || rel.version[0] == 'V')) rel.version.erase(0, 1);
        rel.body = r.value("body", std::string());
        for (auto& a : r.value("assets", nlohmann::json::array())) {
            std::string n = a.value("name", std::string());
            if (n.size() > 8 && n.substr(n.size() - 8) == ".ghpatch") {
                rel.url = a.value("browser_download_url", std::string());
                rel.size = a.value("size", (uint64_t)0);
            }
        }
        if (!rel.version.empty() && !rel.url.empty() && (rel.url.rfind("https://", 0) == 0 || (test && rel.url.rfind("file://", 0) == 0)))
            out.push_back(rel);
    }
    std::sort(out.begin(), out.end(), [](const Release& a, const Release& b) { return vercmp(a.version, b.version) < 0; });
    return true;
}

static bool fetch_patch(const Release& r, const fs::path& game, Payload& p, std::atomic<double>* frac, std::string& err) {
    fs::path dst = game / "backups" / "downloads" / u8("update-" + r.version + ".ghpatch");
    if (!download(r.url, dst, r.size, frac, err)) return false;
    if (!open_payload(u8s(dst), p, err)) {
        std::error_code ec;
        fs::remove(dst, ec);  // a bad copy is fetched fresh next time
        return false;
    }
    if (p.m.notes.empty()) p.m.notes = r.body;
    return true;
}

bool plan_online(const std::string& repo, const fs::path& game, const std::string& have, Plan& plan,
                 std::atomic<double>* frac, std::string& err) {
    std::vector<Release> rel;
    if (!fetch_releases(repo, rel, err)) return false;
    std::vector<Release> newer;
    for (auto& r : rel) if (vercmp(r.version, have) > 0) newer.push_back(r);
    plan = Plan{};
    if (newer.empty()) return true;
    // newest first: one patch often covers several old versions
    std::atomic<double> part{0};
    Payload last;
    if (!fetch_patch(newer.back(), game, last, &part, err)) return false;
    if (std::find(last.m.from.begin(), last.m.from.end(), have) != last.m.from.end()) {
        plan.chain.push_back(last);
    } else {
        // step by step, oldest first
        std::string cur = have;
        for (size_t i = 0; i < newer.size(); i++) {
            Payload p;
            if (i + 1 == newer.size()) p = last;
            else if (!fetch_patch(newer[i], game, p, &part, err)) return false;
            if (frac) *frac = (double)(i + 1) / (double)newer.size();
            if (vercmp(p.m.to, cur) <= 0) continue;
            if (std::find(p.m.from.begin(), p.m.from.end(), cur) == p.m.from.end()) continue;  // doesn't start here: try the next
            cur = p.m.to;
            plan.chain.push_back(p);
        }
        if (plan.chain.empty() || plan.chain.back().m.to != last.m.to) {
            err = "There's no update path from version " + have + " to " + last.m.to + ". Download the full game from GitHub.";
            plan.chain.clear();
            return false;
        }
    }
    if (frac) *frac = 1.0;
    plan.to = plan.chain.back().m.to;
    if (plan.chain.back().m.cumulative) {  // the newest update's notes already list all the earlier ones
        plan.notes = plan.chain.back().m.notes;
        return true;
    }
    for (auto it = plan.chain.rbegin(); it != plan.chain.rend(); ++it) {
        plan.notes += "# Version " + it->m.to + (it->m.date.empty() ? "" : "  (" + it->m.date + ")") + "\n";
        plan.notes += it->m.notes;
        if (!plan.notes.empty() && plan.notes.back() != '\n') plan.notes += "\n";
        plan.notes += "\n";
    }
    return true;
}

}  // namespace ghp
