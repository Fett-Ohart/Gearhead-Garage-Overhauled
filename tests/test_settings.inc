#include "settings.h"
#include <filesystem>

TEST(settings_parse_and_defaults) {
    std::vector<std::string> probs;
    auto s = gh::Settings::parse("# comment\nwidth = 1920\nheight=1080 # trailing\nfullscreen = yes\nscale = smooth\n", &probs);
    CHECK(probs.empty());
    CHECK(s.width == 1920 && s.height == 1080 && s.fullscreen && s.scale == "smooth" && s.vsync);
    auto d = gh::Settings::parse("");
    CHECK(d.width == 1280 && d.height == 960 && !d.fullscreen && d.scale == "sharp");
}

TEST(settings_fps_cap) {
    std::vector<std::string> probs;
    auto s = gh::Settings::parse("fps_cap = 144\n", &probs);
    CHECK(probs.empty() && s.fps_cap == 144);
    CHECK(gh::Settings::parse("").fps_cap == 0);
    auto b = gh::Settings::parse("fps_cap = 5\nfps_cap = fast\nfps_cap = 99999\n", &probs);
    CHECK(probs.size() == 3 && b.fps_cap == 0);
    CHECK(gh::Settings::parse(s.to_text()).fps_cap == 144);
}

TEST(settings_bad_lines_are_skipped) {
    std::vector<std::string> probs;
    auto s = gh::Settings::parse("width = huge\nheight = 100\nscale = blurry\ncolour = red\njunk\nfullscreen = maybe\nvsync = off\n", &probs);
    CHECK(probs.size() == 6);
    CHECK(s.width == 1280 && s.height == 960 && s.scale == "sharp" && !s.fullscreen && !s.vsync);
}

TEST(settings_round_trip_file) {
    auto dir = std::filesystem::temp_directory_path() / "gh_settings_test";
    std::filesystem::remove_all(dir);
    std::string ud = gh::find_userdir(dir.string());
    CHECK(!ud.empty() && std::filesystem::is_directory(dir));
    std::string path = (dir / "settings.ini").string();
    gh::Settings a;
    CHECK(!a.load(path));              // no file yet
    a.width = 2560; a.height = 1440; a.fullscreen = true; a.scale = "pixel";
    CHECK(a.save(path));
    gh::Settings b;
    std::vector<std::string> probs;
    CHECK(b.load(path, &probs) && probs.empty());
    CHECK(b.width == 2560 && b.height == 1440 && b.fullscreen && b.scale == "pixel");
    CHECK(!std::filesystem::exists(path + ".tmp"));
    std::filesystem::remove_all(dir);
}

TEST(settings_command_line_wins) {
    gh::Settings s = gh::Settings::parse("width = 800\nheight = 600\nfullscreen = true\nscale = smooth\n");
    s.apply(gh::parse_options({"--window"}));
    CHECK(!s.fullscreen && s.width == 800 && s.scale == "smooth");
    s.apply(gh::parse_options({"--size", "1920x1080", "--scale", "pixel"}));
    CHECK(s.width == 1920 && s.height == 1080 && s.scale == "pixel");
    s.apply(gh::parse_options({}));    // nothing given: file values stay
    CHECK(s.width == 1920 && !s.fullscreen);
}

TEST(settings_find_assets) {
    CHECK(gh::find_assets(assets_dir()) == std::filesystem::path(assets_dir()).lexically_normal().string());
}

TEST(settings_art) {
    gh::Settings d;
    CHECK(d.art == "upscaled");
    std::vector<std::string> problems;
    auto s = gh::Settings::parse("art = original\n", &problems);
    CHECK(s.art == "original" && problems.empty());
    auto t = gh::Settings::parse("art = blurry\n", &problems);
    CHECK(t.art == "upscaled" && problems.size() == 1);
    CHECK(gh::Settings::parse(s.to_text()).art == "original");
}

TEST(snapshot_names_take_first_free_number) {
    auto dir = std::filesystem::temp_directory_path() / "gh_snap_test";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    CHECK(gh::free_snapshot_name(dir.string()) == (dir / "000.png").string());
    std::ofstream((dir / "000.png").string()) << "x";
    std::ofstream((dir / "002.png").string()) << "x";
    CHECK(gh::free_snapshot_name(dir.string()) == (dir / "001.png").string());
    std::ofstream((dir / "001.png").string()) << "x";
    CHECK(gh::free_snapshot_name(dir.string(), 3).empty());  // full: the original's limit, made small
    CHECK(gh::free_snapshot_name(dir.string(), 5) == (dir / "003.png").string());
    CHECK(gh::kManyPhotos >= 1000000);  // Enhanced: no practical limit
    std::filesystem::remove_all(dir);
}

#include "logfile.h"
TEST(log_file_keeps_last_run) {
    auto dir = std::filesystem::temp_directory_path() / "gh_log_test";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    std::string path = (dir / "gearhead.log").string();
    CHECK(gh::start_log_file(path));
    SDL_Log("first run line");
    gh::stop_log_file();
    CHECK(gh::start_log_file(path));
    SDL_Log("second run line");
    CHECK(gh::log_file_path() == path);
    gh::stop_log_file();
    auto read = [](const std::filesystem::path& p) { std::ifstream f(p); return std::string((std::istreambuf_iterator<char>(f)), {}); };
    CHECK(read(dir / "gearhead.log").find("second run line") != std::string::npos);
    CHECK(read(dir / "gearhead.old.log").find("first run line") != std::string::npos);
    CHECK(gh::log_file_path().empty());
    std::filesystem::remove_all(dir);
}
