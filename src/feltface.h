// Enhanced 3D felt customer faces (test): a felt head drawn live by the game's 3D renderer, posed every frame.
// The model (faces3d/<id>.gltf, made by the Blender felt kit) has named parts: head_* and body_* groups, eye_l/r,
// iris_*, pupil_*, lid_* (pivot at the eye centre), lash_*, brow_l0..4 / brow_r0..4 (inner to outer), lipu0..4 /
// lipd0..3 (upper / lower lip, left to right), mouth_in, teeth, blush_*, tear_*, sweat, furrow, fwr (forehead lines),
// comic extras drop_l0..5 / drop_r0..5 (tear fountains), swd0..3 (sweat trickle), puff_l0..2 / puff_r0..2 (steam)
// and cap_* (pops off when shocked).
// FeltFace animates them: moods (blended), blinks, glances, breathing, head sway, talking and short reactions.
#pragma once
#include <map>
#include <random>
#include <string>
#include <vector>

#include "math3d.h"

namespace gh {

struct Model;

struct FeltMood {  // one mood's face (the Blender kit's numbers, in kit units)
    float bi = 0, bm = 0, bo = 0, bx = 0;  // brow raise inner / middle / outer, inner ends pulled together
    float lid = 0.32f;                      // upper lid: 0 wide open .. 1 shut
    float corner = 0, open = 0;             // mouth corners up (+) / down (-), lower lip drop
    float look_x = 0, look_y = 0;           // eyes looking aside / down
    float blush = 0, tears = 0, sweat = 0, furrow = 0, fwrinkle = 0;
    float steam = 0;                        // angry: felt steam puffs from the ears
    float sway = 1;                         // how much the head moves at rest (worried: more, sad: less)
};

// The 16 moods of the painted faces (and "neutral"); unknown names give neutral.
FeltMood felt_mood(const std::string& name);

class FeltFace {
public:
    void bind(const Model& m);                   // reads each part's pivot
    void set_mood(const std::string& name);      // blends to it over ~0.3 s
    void talk(float seconds);                    // moves the mouth for this long
    void set_mouth(float open);                  // drive the mouth from the voice (< 0: back to talk())
    void react(const std::string& what);         // "nod", "shake", "shrug", "pop" (the cap jumps)
    void update(float dt);
    // This frame's matrices (model space) and the nodes to leave out.
    void pose(std::map<std::string, Mat4>& xf, std::vector<std::string>& hidden) const;
    Vec3 head_center() const { return head_c_; }
    int syllables() const { return syll_; }      // counts each spoken syllable (for the babble voice)
    float syllable_open() const { return mouth_target_; }

private:
    std::map<std::string, Vec3> pivot_;
    std::vector<std::string> nodes_;
    Vec3 head_c_{0, 0, 0};
    FeltMood cur_, target_;
    std::string mood_ = "neutral";
    float t_ = 0;
    float blink_at_ = 1.5f, blink_t_ = -1;      // next blink time; time into the current blink (< 0 none)
    bool double_blink_ = false;
    float look_at_ = 0.8f, gx_ = 0, gy_ = 0, gtx_ = 0, gty_ = 0;  // glances
    float talk_left_ = 0, mouth_ = 0, mouth_target_ = 0, syllable_at_ = 0;
    std::string react_;
    float react_t_ = -1, pop_t_ = -1;
    int syll_ = 0;
    float mouth_voice_ = -1;
    std::mt19937 rng_{20261216};
    float rnd(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng_); }
};

}  // namespace gh
