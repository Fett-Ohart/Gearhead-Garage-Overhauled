#include "assets.h"
#include "u8path.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#define STBI_ONLY_TGA
#include <stb/stb_image.h>

namespace fs = std::filesystem;

namespace gh {

bool AssetPack::open(const std::string& root) {
    root_ = root;
    manifest_.clear();
    std::ifstream m(u8path(root) / "MANIFEST.txt");
    if (!m) {
        error_ = "no MANIFEST.txt in '" + root + "' (build it with tools/build_assets.py)";
        return false;
    }
    std::string line;
    while (std::getline(m, line)) {
        // "<64 hex sha256>  <relative path>"
        if (line.size() > 66) manifest_.push_back(line.substr(66));
    }
    if (manifest_.empty()) { error_ = "MANIFEST.txt is empty"; return false; }
    error_.clear();
    return true;
}

std::string AssetPack::full(const std::string& rel) const { return u8str(u8path(root_) / u8path(rel)); }

bool AssetPack::exists(const std::string& rel) const {
    std::error_code ec;
    return fs::is_regular_file(u8path(full(rel)), ec);
}

std::optional<std::vector<uint8_t>> AssetPack::read_bytes(const std::string& rel) const {
    std::ifstream f(u8path(full(rel)), std::ios::binary);
    if (!f) { error_ = "cannot open " + rel; return std::nullopt; }
    std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    return d;
}

std::optional<Image> AssetPack::load_image(const std::string& rel) const {
    auto bytes = read_bytes(rel);
    if (!bytes) return std::nullopt;
    int w = 0, h = 0, n = 0;
    uint8_t* px = stbi_load_from_memory(bytes->data(), int(bytes->size()), &w, &h, &n, 4);
    if (!px) { error_ = "cannot decode " + rel + ": " + stbi_failure_reason(); return std::nullopt; }
    Image img;
    img.width = w;
    img.height = h;
    img.rgba.assign(px, px + size_t(w) * h * 4);
    stbi_image_free(px);
    return img;
}

std::optional<std::pair<int, int>> AssetPack::image_size(const std::string& rel) const {
    auto bytes = read_bytes(rel);
    if (!bytes) return std::nullopt;
    int w = 0, h = 0, n = 0;
    if (!stbi_info_from_memory(bytes->data(), int(bytes->size()), &w, &h, &n)) {
        error_ = "cannot read size of " + rel;
        return std::nullopt;
    }
    return std::make_pair(w, h);
}

std::optional<nlohmann::json> AssetPack::load_json(const std::string& rel) const {
    auto bytes = read_bytes(rel);
    if (!bytes) return std::nullopt;
    auto j = nlohmann::json::parse(bytes->begin(), bytes->end(), nullptr, false);
    if (j.is_discarded()) { error_ = "bad JSON in " + rel; return std::nullopt; }
    return j;
}

std::optional<Sound> AssetPack::load_sound(const std::string& rel) const {
    SDL_AudioSpec spec{};
    Uint8* buf = nullptr;
    Uint32 len = 0;
    if (!SDL_LoadWAV(full(rel).c_str(), &spec, &buf, &len)) {
        error_ = "cannot load " + rel + ": " + SDL_GetError();
        return std::nullopt;
    }
    Sound s;
    s.freq = spec.freq;
    s.channels = spec.channels;
    s.format = int(spec.format);
    s.data.assign(buf, buf + len);
    SDL_free(buf);
    return s;
}

std::vector<std::string> AssetPack::list(const std::string& rel_dir) const {
    std::vector<std::string> out;
    std::error_code ec;
    for (auto& e : fs::directory_iterator(u8path(full(rel_dir)), ec)) out.push_back(u8str(e.path().filename()));
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<std::string> AssetPack::missing_files() const {
    std::vector<std::string> out;
    for (auto& f : manifest_)
        if (!exists(f)) out.push_back(f);
    return out;
}

}  // namespace gh
