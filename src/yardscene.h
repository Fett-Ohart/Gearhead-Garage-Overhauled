// Enhanced JunkYard rows (Fett's pick V4, pick and pull): the 3D salvage yard the wrecks stand in. Dirt, a chain-link
// fence with posts, crushed-car stacks, the office shack with its U-PULL-IT sign, a crane with a magnet and the
// crusher. Wrecks stand in yardstock::kRows rows of kPerRow (yardstock.h slots); the camera walks the lane beside
// a row to the wreck on show. Built in code like the car lot's dressing (outdoor_build.h).
#pragma once

#include <array>
#include <string>
#include <vector>

#include "math3d.h"
#include "model.h"

namespace gh {

inline constexpr float kYardGround = -12.0f;
inline constexpr float kYardRowGap = 760.0f;    // x between rows
inline constexpr float kYardCarGap = 440.0f;    // z between wrecks in a row
inline constexpr float kYardRowZ0 = -1100.0f;   // z of a row's first wreck

// The yard's dressing (node groups "yard:*"). dirt: the ground picture (nullptr: plain noise); paints: colors for
// the crushed cars.
// holiday (holidaydeco, Holiday Events Full): the shack's door, sign and roof edge, the crushed-car stacks, the
// crane's tip, the fences.
Model make_yard_dressing(const Image* dirt, const std::vector<std::array<float, 3>>& paints, const std::string& holiday = "");
// Where a wreck in the slot stands: its world place for a model whose center is c and whose wheels (or blocks)
// rest at y = rest. turn: the yaw used (rows alternate, a little crooked per slot).
Mat4 yard_slot_place(int slot, Vec3 c, float rest, float* turn = nullptr);
// The lane x the camera walks for a row (between it and the next row out).
float yard_lane_x(int row);

}  // namespace gh
