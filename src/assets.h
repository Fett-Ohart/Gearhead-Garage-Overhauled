// Reads the converted asset pack (assets/out, made by tools/build_assets.py).
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

namespace gh {

struct Image {
    int width = 0, height = 0;
    std::vector<uint8_t> rgba;  // width * height * 4 bytes, top row first
};

struct Sound {
    int freq = 0, channels = 0;
    int format = 0;             // SDL_AudioFormat value
    std::vector<uint8_t> data;  // raw samples
};

class AssetPack {
public:
    // Opens the pack folder. Fails (returns false, see error()) if it is not a built asset pack.
    bool open(const std::string& root);
    const std::string& root() const { return root_; }
    const std::string& error() const { return error_; }

    // Paths are relative to the pack root, with '/' separators, e.g. "gfx/Gfx24/workshop.png".
    bool exists(const std::string& rel) const;
    std::optional<std::vector<uint8_t>> read_bytes(const std::string& rel) const;
    std::optional<Image> load_image(const std::string& rel) const;       // PNG, JPG, BMP, TGA
    std::optional<std::pair<int, int>> image_size(const std::string& rel) const;  // reads only the header
    std::optional<nlohmann::json> load_json(const std::string& rel) const;
    std::optional<Sound> load_sound(const std::string& rel) const;       // WAV
    std::vector<std::string> list(const std::string& rel_dir) const;    // file and folder names, sorted

    // Number of files listed in MANIFEST.txt and how many of them are missing on disk.
    size_t manifest_size() const { return manifest_.size(); }
    std::vector<std::string> missing_files() const;

private:
    std::string full(const std::string& rel) const;
    std::string root_;
    mutable std::string error_;
    std::vector<std::string> manifest_;
};

}  // namespace gh
