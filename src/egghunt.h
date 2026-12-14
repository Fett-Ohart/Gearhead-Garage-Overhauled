#pragma once
// Easter egg hunt (holiday pick J2, Enhanced): a story job's "eggs" are painted eggs hidden on top of parts of the
// job car. Clicking one in the Workshop finds it; each egg found is a tip at the end of the job.
#include <string>
#include <vector>

#include "model.h"

namespace gh {

class Auto;
struct CarDef;
struct Mechanic;

namespace egghunt {

constexpr int kColors = 5;
struct Egg {
    Vec3 pos;          // car space: the egg's middle
    std::string node;  // the mesh node it sits on (hidden with it)
    int color = 0;     // 0..kColors-1
};
// n spots on fitted stock parts of the car, spread out, the same every time for this seed (the job id).
std::vector<Egg> spots(const Model& car, const CarDef& def, const Auto& state, int n, int seed);
// One painted egg (shell and band), standing on y = 0, about 6 cm tall.
Model egg_model(int color);
constexpr float kHalfHeight = 3.4f;
// Which eggs of this job were found (Mechanic::stats "eggs:<job>", a bit each).
unsigned found(const Mechanic& m, int job);
void set_found(Mechanic& m, int job, int egg);
int count(unsigned mask);

}  // namespace egghunt
}  // namespace gh
