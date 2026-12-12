#include "assets.h"
#include "settings.h"
#include <filesystem>
#include <cctype>
#include <cstdlib>
#include <fstream>

// Tests run against the real asset pack. GH_ASSETS overrides the folder; otherwise the repo's assets/out, or
// (Windows test kit, copied to another PC) the assets folder found beside gh_tests.exe like the game does.
static std::string assets_dir() {
    if (const char* e = std::getenv("GH_ASSETS")) return e;
    std::error_code ec;
    if (std::filesystem::is_regular_file(gh::u8path(GH_DEFAULT_ASSETS) / "MANIFEST.txt", ec)) return GH_DEFAULT_ASSETS;
    return gh::find_assets("");
}

// The game's portable folder carries a trimmed pack (no 8-bit art, no original saves); a few checks need the full one.
static bool full_pack(const gh::AssetPack& p) { return p.exists("mechanics/0.mek.json"); }

TEST(assets_open_and_manifest) {
    gh::AssetPack p;
    CHECK(!p.open("/nonexistent"));
    CHECK(!p.error().empty());
    CHECK(p.open(assets_dir()));
    CHECK(p.manifest_size() > (full_pack(p) ? 1000u : 500u));
    CHECK(p.missing_files().empty());
}

TEST(assets_images) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    auto a = p.load_image("gfx/Gfx24/auction.png");      // 24-bit screen
    CHECK(a && a->width == 640 && a->height == 480 && a->rgba.size() == 640u * 480 * 4);
    if (full_pack(p)) {
        auto b = p.load_image("gfx/Gfx8/auction.png");   // 8-bit paletted version of the same screen
        CHECK(b && b->width == 640 && b->height == 480);
    }
    auto c = p.load_image("jobs/random/annie-h.jpg");     // JPG customer face
    CHECK(c && c->width == 195 && c->height == 197);
    auto d = p.load_image("decals/flags/img000.png");
    CHECK(d && d->width == 32 && d->height == 32);
    CHECK(a && a->rgba[3] == 255);                        // opaque
    CHECK(!p.load_image("gfx/Gfx24/nope.png"));
    CHECK(!p.load_image("decals/flags/flags.dpk.json"));  // not an image
}

TEST(assets_json) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    auto r = p.load_json("cars/report.json");
    CHECK(r && r->is_array() && r->size() == 14);  // 167 minus the 27 in data/cars_removed.txt
    auto car = p.load_json("cars/Mustang/car.json");
    CHECK(car && car->is_object());
}

TEST(assets_sounds) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    auto s = p.load_sound("sound/Sound16/air/air7.wav");
    CHECK(s && s->freq == 22050 && s->channels == 1 && s->data.size() == 14304);
    CHECK(!p.load_sound("sound/Sound16/air/none.wav"));
    auto names = p.list("sound/Sound16/air");
    CHECK(names.size() == 2 && names[0] == "air7.wav");
}

// Improved sounds (part 5.8, tools/import_sounds.py): 48 kHz copies beside the originals in hd/, same length.
TEST(assets_improved_sounds) {
    gh::AssetPack p;
    if (!p.open(assets_dir()) || !p.exists("hd/sound/Sound16/music/loop1.wav")) return;  // pack built without the zip
    for (const char* rel : {"sound/Sound16/music/loop1.wav", "sound/Sound16/air/air7.wav"}) {
        auto o = p.load_sound(rel), h = p.load_sound(std::string("hd/") + rel);
        CHECK(o && h && h->freq == 48000 && h->channels == o->channels);
        if (!o || !h) continue;
        const double lo = double(o->data.size()) / (o->freq * o->channels), lh = double(h->data.size()) / (h->freq * h->channels);
        CHECK(std::abs(lo - lh) < 0.05 * 2);  // both 16-bit: seconds x2 bytes
    }
}

// Loads every image, JSON file and sound in the pack. Slow, so it only runs with GH_FULL=1.
TEST(assets_load_everything) {
    if (!std::getenv("GH_FULL")) return;
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    std::ifstream m(assets_dir() + "/MANIFEST.txt");
    std::string line;
    int images = 0, hd = 0, json = 0, sounds = 0, bad = 0;
    while (std::getline(m, line)) {
        std::string f = line.substr(66), ext = f.substr(f.find_last_of('.') + 1);
        for (auto& ch : ext) ch = char(std::tolower(ch));
        bool ok = true;
        if (ext == "png" || ext == "jpg" || ext == "bmp") { ok = bool(p.load_image(f)); ++(f.rfind("hd/", 0) == 0 ? hd : images); }
        else if (ext == "json" || ext == "gltf") { ok = bool(p.load_json(f)); ++json; }
        else if (ext == "wav") { ok = bool(p.load_sound(f)); ++sounds; }
        if (!ok) { ++bad; std::printf("  failed: %s (%s)\n", f.c_str(), p.error().c_str()); }
    }
    std::printf("  loaded %d images (+%d upscaled), %d JSON, %d sounds\n", images, hd, json, sounds);
    CHECK(bad == 0);
    CHECK(images == 1052 && hd == 943 && json == 312 && (sounds == 166 || sounds == 166 + 83));  // + improved sounds (5.8)  // incl. 5 scenes; 27 cars left out (data/cars_removed.txt)
}
