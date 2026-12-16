// People made in 3D (Enhanced): the auction crowd in the hall's seats, the two auctioneers on the stage, and the
// people on the car lot. One character recipe (PersonLook) drives both the 3D body built here and the painted
// portrait of a named character, so hats and clothes match. Named characters live in data/people/people.json
// (out/people/people.json in the asset pack), an array of recipes keyed by "id"; crowd extras are made from a
// seed by person_look(seed).
//
// A person is built standing, feet on y = 0, facing -z, x to their right, in centimeters (a grown man is about
// 175 tall). Every body part is its own node, "<prefix>:<bone>", and moves by a matrix (Renderer3D::Item
// node_xf) worked out from a PersonPose by person_pose_nodes: bend at the hips, waist, neck, shoulders, elbows,
// hips and knees, like a jointed doll. Held things (paddle, gavel) are nodes of their own so they can be hidden.
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "math3d.h"
#include "model.h"

namespace gh {

struct PersonLook {
    std::string id;                 // named characters only ("buyer_07", "auctioneer_m")
    bool woman = false;
    int build = 1;                  // 0 slim, 1 average, 2 heavy
    int age = 1;                    // 0 young, 1 adult, 2 senior ("age" in JSON: teen young adult senior)
    bool teen = false;              // young and still growing
    int skin = 1;                   // 0..5, light to dark (kSkinTones)
    std::string hair = "short";     // bald short long ponytail bun curly slick spiky bob combover mohawk
    uint32_t hair_colour = 0x4a3020;
    std::string hat = "none";       // none cap cowboy flatcap beanie (= knit) sunhat police bandana ranger balaclava hardhat santa
    uint32_t hat_colour = 0x8a2a20;
    std::string top = "tshirt";     // tshirt flannel workjacket overalls blazer hoodie blouse vest suit uniform coverall racing
    uint32_t top_colour = 0x3a5070;
    uint32_t legs_colour = 0x2c3a52;
    std::string glasses = "none";   // none round shades
    std::string beard = "none";     // none stubble full moustache handlebar goatee
    uint32_t beard_colour = 0;      // 0 = the hair color
    std::string earrings = "none";  // none gold silver pearl
    nlohmann::json portrait;        // 2D-only face details (the portrait painter's); kept, not used in 3D
    nlohmann::json extra;           // other keys of the entry (name, roles, vehicles, kind...), kept as they were
};

inline constexpr uint32_t kSkinTones[6] = {0xf4d6c2, 0xf2c9a0, 0xd9a274, 0xb98258, 0x8f5b3b, 0x6a3f28};

// A crowd extra from a seed: the same seed always gives the same person.
PersonLook person_look(uint32_t seed);
// Recipes to and from JSON (keys not used here kept in `extra`, missing keys keep the defaults; colors "#rrggbb").
PersonLook person_look_from_json(const nlohmann::json& j);
nlohmann::json person_look_to_json(const PersonLook& p);
// Named characters from a people.json array (bad entries left out).
std::vector<PersonLook> people_from_json(const nlohmann::json& j);
// The two auctioneers, as shipped in data/people/people.json (used when the pack has no people file).
PersonLook auctioneer_look(bool woman);

// People in the 3D scenes stand at the official cars' scale: world units per centimeter (a Mustang is 101 units tall).
inline constexpr float kPersonScale = 0.75f;
// Where a person goes in a scene: standing at `at`, turned by yaw about up (0: facing -z, pi: facing +z), scaled.
inline Mat4 person_place(Vec3 at, float yaw, float scale = kPersonScale) {
    Mat4 s;
    s.at(0, 0) = s.at(1, 1) = s.at(2, 2) = scale;
    return translate(at) * rotate({0, 1, 0}, yaw) * s;
}

// How tall the person stands (cm), and the height of their shoulder joints and hips above the floor.
float person_height(const PersonLook& p);

// What a person can hold (built as extra nodes, hidden unless shown): a numbered bid paddle in the right hand, a
// gavel in the right hand.
struct PersonProps {
    int paddle = 0;  // the paddle's number (0: no paddle)
    bool gavel = false;
};
// The person, built standing. Nodes "<prefix>:pelvis", ":spine", ":head", ":arm_l", ":arm_r", ":fore_l",
// ":fore_r", ":thigh_l", ":thigh_r", ":shin_l", ":shin_r", ":paddle", ":gavel". Textures (shirt check, paddle
// number) are appended to `textures` and parts point at them.
void add_person(Model& into, const PersonLook& p, const std::string& prefix, const PersonProps& props = {});
Model make_person(const PersonLook& p, const std::string& prefix = "person", const PersonProps& props = {});
// Node names that are held things, for hiding: "<prefix>:paddle", "<prefix>:gavel".
std::string person_prop_node(const std::string& prefix, const char* prop);

// A pose: angles in radians. Pitch turns forward (toward where they face), yaw turns to their left, roll leans
// to their right... Each arm: fwd lifts it forward, out lifts it to the side, twist turns it about itself; elbow
// bends the forearm up. Each leg: fwd lifts the thigh forward, out spreads it; knee bends the shin back.
struct PersonPose {
    Vec3 offset{0, 0, 0};  // the whole body moved (cm)
    float yaw = 0;         // the whole body turned about the feet
    float pelvis_pitch = 0;
    float spine_pitch = 0, spine_yaw = 0, spine_roll = 0;
    float head_pitch = 0, head_yaw = 0, head_roll = 0;
    // 0 left, 1 right. Turned in this order: swing (the lifted arm turned about up, toward the front), out (lifted
    // to the side), fwd (lifted forward), twist. To point at a way `dir` (+ left of ahead): out ~1.35 and swing
    // pi/2 - dir (left arm) or pi/2 + dir (right arm).
    float arm_fwd[2] = {0, 0}, arm_out[2] = {0.06f, 0.06f}, arm_swing[2] = {0, 0}, arm_twist[2] = {0, 0}, elbow[2] = {0.12f, 0.12f};
    float leg_fwd[2] = {0, 0}, leg_out[2] = {0, 0}, knee[2] = {0, 0};
};
// Matrices for every node of the person at `prefix`, in the person's own space (before the item's transform).
void person_pose_nodes(const PersonLook& p, const std::string& prefix, const PersonPose& pose,
                       std::map<std::string, Mat4>& out);

// Ready poses. t: seconds (for a little life: breathing, weight shifting); seed spreads people apart in time.
PersonPose pose_standing(float t, uint32_t seed = 0);
// Seated on a chair whose seat is `seat` cm high, hips at z = 0, back toward +z.
PersonPose pose_seated(const PersonLook& p, float seat);
// Walking: phase 0..1 is one full stride (left foot forward at 0). The body stays at its spot: move it along the
// way it faces at about person_stride(p) cm per phase.
// height: person_height(p), so the planted foot stays on the floor.
PersonPose pose_walking(float phase, float height = 172);
float person_stride(const PersonLook& p);
// Blends two poses (k 0: a, 1: b).
PersonPose pose_mix(const PersonPose& a, const PersonPose& b, float k);

// The auction crowd's life (Enhanced hall). Seat people now and then turn their heads, glance at whoever just bid,
// and a bidder raises their paddle while bid_raise counts down. raise: seconds left of the paddle being up (0 = down),
// out of kPaddleUp. look: where they look, as a head turn (radians, + to their left).
inline constexpr float kPaddleUp = 1.4f;
PersonPose crowd_pose(const PersonLook& p, float seat, float t, uint32_t seed, float raise, float look);

// The two auctioneers on the stage: the auctioneer at the podium (gavel in hand) and the ring worker on the stage
// floor who spots bids. Events from the sale drive their gestures; tick moves them on.
struct AuctionStaff {
    enum class Call { none, once, twice };
    // Where things are, as turns (radians about up, + to the left of where they face) seen from each of them.
    void bid(float podium_dir, float ring_dir);   // someone bid: both look and point that way
    void car(float podium_dir, float ring_dir);   // a new car came up: an arm sweep toward it
    void call(Call c);                            // going once / going twice: the gavel goes up
    void sold();                                  // the gavel comes down
    void tick(float dt);
    PersonPose podium_pose() const;
    PersonPose ring_pose() const;
    float t = 0;               // seconds since the staff started
    float bang = -1;           // time of the gavel's fall (-1 none)
    float gavel_up = 0;        // 0..1, the gavel raised for the calls
    float gavel_target = 0;
    float point_at = -100, point_dir_p = 0, point_dir_r = 0;  // the last bid
    float sweep_at = -100, sweep_dir_p = 0, sweep_dir_r = 0;  // the last new car
    bool talking = false;      // the sale is open: the auctioneer calls (head bob, free hand)
};

}  // namespace gh
