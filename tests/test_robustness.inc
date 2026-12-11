// Stress checks: bad input must never crash, only be rejected or skipped.
#include <filesystem>
#include <fstream>
#include <random>

TEST(robust_settings_random_text) {
    std::mt19937 rng(12345);
    const std::string alphabet = "widthheightfullscreenscalevsync=#\n \t0123456789-xyz\r\xff";
    for (int i = 0; i < 3000; ++i) {
        std::string t;
        int len = int(rng() % 200);
        for (int k = 0; k < len; ++k) t += alphabet[rng() % alphabet.size()];
        auto s = gh::Settings::parse(t);
        if (s.width < 320 || s.height < 320 / 2 || (s.scale != "sharp" && s.scale != "smooth" && s.scale != "pixel")) {
            CHECK(false);
            break;
        }
    }
    CHECK(true);
}

TEST(robust_options_random_args) {
    std::mt19937 rng(777);
    const std::vector<std::string> words = {"--size", "--frames", "--scale", "--pointer", "--clicks", "--assets",
                                            "1x1", "99999x2", "640x480", "-5", "abc", "", "sharp", "1,2", "--fullscreen"};
    for (int i = 0; i < 3000; ++i) {
        std::vector<std::string> a;
        int n = int(rng() % 6);
        for (int k = 0; k < n; ++k) a.push_back(words[rng() % words.size()]);
        auto o = gh::parse_options(a);
        if (o.error.empty() && (o.width < 320 || o.height < 240 || o.frames < 0)) { CHECK(false); break; }
    }
    CHECK(true);
}

// A tiny pack in a temp folder with a broken screens.json and a broken PNG.
TEST(robust_bad_pack_files) {
    namespace fs = std::filesystem;
    fs::path d = fs::temp_directory_path() / "gh_bad_pack";
    fs::remove_all(d);
    fs::create_directories(d / "ui");
    std::ofstream(d / "MANIFEST.txt") << std::string(64, '0') << "  ui/screens.json\n";
    std::ofstream(d / "bad.png") << "\x89PNG\r\n\x1a\n garbage";
    gh::AssetPack p;
    CHECK(p.open(d.string()));
    CHECK(!p.load_image("bad.png"));
    const char* broken[] = {
        "", "{", "[]", "{\"screens\":{}}", "{\"start\":\"x\",\"screens\":{}}",
        "{\"start\":\"a\",\"screens\":{\"a\":{}}}",
        "{\"start\":\"a\",\"screens\":{\"a\":{\"background\":\"x.png\",\"buttons\":[{\"id\":\"b\",\"rect\":[1,2]}]}}}",
        "{\"start\":\"a\",\"screens\":{\"a\":{\"background\":\"x.png\",\"buttons\":[{\"id\":\"b\",\"pos\":[1,2],\"images\":[\"bad.png\"]}]}}}",
        "{\"start\":\"a\",\"screens\":{\"a\":{\"background\":5,\"buttons\":[]}}}",
    };
    for (const char* j : broken) {
        std::ofstream(d / "ui" / "screens.json", std::ios::trunc) << j;
        gh::Ui ui;
        CHECK(!ui.load(p));
        CHECK(!ui.error().empty());
    }
    fs::remove_all(d);
}
