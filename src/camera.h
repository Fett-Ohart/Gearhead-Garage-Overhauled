// Orbit camera for the 3D views, plus the mouse controls that move it.
// Kept free of GPU code so the tests can check it.
#pragma once
#include <algorithm>
#include <cmath>

#include "math3d.h"

namespace gh {

struct Camera {
    // Orbit camera around `target`: yaw/pitch in radians, distance in model units.
    Vec3 target;
    float yaw = 0.6f, pitch = 0.3f, distance = 500;
    float fov_y = 0.75f;
    float ortho = 0;  // > 0: drawn flat (orthographic), this many units from the middle of the view to its top
    float min_distance = 1, max_distance = 1e6f;
    float min_pitch = kMinPitch;  // lower while the car is up on the Workshop lift (shop growth E1)

    Vec3 eye() const {
        float cp = std::cos(pitch);
        return target + Vec3{std::cos(yaw) * cp, std::sin(pitch), std::sin(yaw) * cp} * distance;
    }

    static constexpr float kMinPitch = -0.15f;   // a little below the car
    static constexpr float kMaxPitch = 1.45f;    // almost straight down
    static constexpr float kTurnPerPixel = 0.01f;

    // Frames a model of this size: starting view, zoom limits.
    void frame(Vec3 center, float radius) {
        target = center;
        min_distance = radius * 1.2f;
        max_distance = radius * 6.0f;
        distance = radius * 2.6f;
        yaw = 0.6f;
        pitch = 0.3f;
    }
    // Right-mouse drag: dx/dy in window pixels.
    void drag(float dx, float dy) {
        yaw += dx * kTurnPerPixel;
        yaw = std::remainder(yaw, 6.2831853f);
        pitch = std::clamp(pitch + dy * kTurnPerPixel, std::min(min_pitch, kMinPitch), kMaxPitch);
    }
    // Mouse wheel: positive = zoom in.
    void zoom(float wheel) {
        distance = std::clamp(distance * std::pow(0.88f, wheel), min_distance, max_distance);
    }
};

}  // namespace gh
