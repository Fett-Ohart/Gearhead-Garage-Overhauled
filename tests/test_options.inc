#include "options.h"

TEST(options_defaults) {
    auto o = gh::parse_options({});
    CHECK(o.error.empty());
    CHECK(o.width == 1280 && o.height == 960);
    CHECK(!o.fullscreen);
}

TEST(options_size_and_flags) {
    auto o = gh::parse_options({"--size", "3840x2160", "--fullscreen", "--frames", "5", "--assets", "/x"});
    CHECK(o.error.empty());
    CHECK(o.width == 3840 && o.height == 2160);
    CHECK(o.fullscreen);
    CHECK(o.frames == 5);
    CHECK(o.assets == "/x");
}

TEST(options_errors) {
    CHECK(!gh::parse_options({"--size", "big"}).error.empty());
    CHECK(!gh::parse_options({"--size", "100x100"}).error.empty());
    CHECK(!gh::parse_options({"--size"}).error.empty());
    CHECK(!gh::parse_options({"--frames", "-1"}).error.empty());
    CHECK(!gh::parse_options({"--bogus"}).error.empty());
}
