#include "camera.h"

TEST(camera_frame_and_limits) {
    gh::Camera c;
    c.frame({1, 2, 3}, 100);
    auto near = [](float a, float b) { return std::fabs(a - b) < 1e-3f; };
    CHECK(near(c.distance, 260.f) && near(c.min_distance, 120.f) && near(c.max_distance, 600.f));
    gh::Vec3 e = c.eye();
    float d = gh::length(e - c.target);
    CHECK(d > 259.f && d < 261.f);
    for (int i = 0; i < 100; ++i) c.zoom(1);      // zoom in a lot: stops at the limit
    CHECK(c.distance == c.min_distance);
    for (int i = 0; i < 100; ++i) c.zoom(-1);
    CHECK(c.distance == c.max_distance);
    c.drag(0, 100000);                            // can't go over the top
    CHECK(c.pitch == gh::Camera::kMaxPitch);
    c.drag(0, -100000);                           // or far under the car
    CHECK(c.pitch == gh::Camera::kMinPitch);
    float y0 = c.yaw;
    c.drag(10, 0);
    CHECK(std::fabs(c.yaw - (y0 + 0.1f)) < 1e-4f);
    for (int i = 0; i < 5000; ++i) c.drag(97, 0);  // spinning round stays a small angle
    CHECK(std::fabs(c.yaw) <= 3.15f);
    CHECK(std::isfinite(c.eye().x));
}

TEST(options_camera) {
    auto o = gh::parse_options({"--camera", "100,-20,2"});
    CHECK(o.error.empty() && o.cam_dx == 100 && o.cam_dy == -20 && o.cam_wheel == 2);
    CHECK(!gh::parse_options({"--camera", "100,-20"}).error.empty());
    CHECK(!gh::parse_options({"--camera", "a,b,c"}).error.empty());
    CHECK(!gh::parse_options({"--camera"}).error.empty());
}
