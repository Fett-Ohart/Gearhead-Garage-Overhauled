#include "lotpeople.h"

#include <algorithm>
#include <cmath>

namespace gh {

LotFootprint lot_footprint(Vec3 mn, Vec3 mx, const Mat4& place) {
    Vec3 lo{1e30f, 0, 1e30f}, hi{-1e30f, 0, -1e30f};
    float y = 1e30f;
    for (float x : {mn.x, mx.x})
        for (float z : {mn.z, mx.z}) {
            const Vec3 w = place.point({x, mn.y, z});
            lo = {std::min(lo.x, w.x), 0, std::min(lo.z, w.z)};
            hi = {std::max(hi.x, w.x), 0, std::max(hi.z, w.z)};
            y = std::min(y, w.y);
        }
    return {{(lo.x + hi.x) * 0.5f, y, (lo.z + hi.z) * 0.5f}, (hi.x - lo.x) * 0.5f, (hi.z - lo.z) * 0.5f};
}

namespace {
float face_towards(Vec3 from, Vec3 to) { return std::atan2(-(to.x - from.x), -(to.z - from.z)); }
}

Vec3 lot_buyer_spot(const LotFootprint& car, Vec3 eye, float& yaw) {
    // the long sides of the car: lot cars are longer along x, so the sides are at +-z
    const bool along_x = car.half_x >= car.half_z;
    Vec3 at = car.centre;
    if (along_x) {
        const float s = eye.z >= car.centre.z ? 1.0f : -1.0f;
        at.z += s * (car.half_z + 45);
        at.x += car.half_x * 0.25f;  // by the front door, not in the middle
    } else {
        const float s = eye.x >= car.centre.x ? 1.0f : -1.0f;
        at.x += s * (car.half_x + 45);
        at.z += car.half_z * 0.25f;
    }
    yaw = face_towards(at, car.centre);
    return at;
}

const PersonLook* customer_for_face(const std::vector<PersonLook>& people, const std::string& face) {
    if (face.rfind("faces/people/", 0) == 0) {  // a painted person (people.json): faces/people/<id>/<mood>.jpg
        const std::string id = face.substr(13, face.find('/', 13) == std::string::npos ? std::string::npos : face.find('/', 13) - 13);
        for (const auto& p : people)
            if (p.id == id) return &p;
        return nullptr;
    }
    std::string n = face.substr(face.find_last_of('/') == std::string::npos ? 0 : face.find_last_of('/') + 1);
    n = n.substr(0, n.find_first_of("-."));
    std::transform(n.begin(), n.end(), n.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    if (n.empty()) return nullptr;
    for (const auto& p : people)
        if (p.id == "customer_" + n) return &p;
    return nullptr;
}

LotWalk lot_browser_walk(const LotFootprint& car, const PersonLook& look, float t, uint32_t seed) {
    const float m = kLotWalkMargin;
    const Vec3 c[4] = {{car.centre.x - car.half_x - m, car.centre.y, car.centre.z - car.half_z - m},
                       {car.centre.x + car.half_x + m, car.centre.y, car.centre.z - car.half_z - m},
                       {car.centre.x + car.half_x + m, car.centre.y, car.centre.z + car.half_z + m},
                       {car.centre.x - car.half_x - m, car.centre.y, car.centre.z + car.half_z + m}};
    const float stride = person_stride(look) * kPersonScale;  // lot units per stride
    const float stride_time = 1.15f;                           // an unhurried walk
    const float speed = stride / stride_time, pause = 2.6f;
    float leg[4], total = 0;
    for (int i = 0; i < 4; ++i) {
        const Vec3 a = c[i], b = c[(i + 1) % 4];
        leg[i] = std::hypot(b.x - a.x, b.z - a.z) / speed + pause;
        total += leg[i];
    }
    float u = std::fmod(t + float(seed % 1000) * 0.37f, total);
    if (u < 0) u += total;
    LotWalk w;
    for (int i = 0; i < 4; ++i) {
        if (u > leg[i]) { u -= leg[i]; continue; }
        const Vec3 a = c[i], b = c[(i + 1) % 4];
        const float walk = leg[i] - pause;
        if (u < walk) {  // walking along this side
            const float k = u / walk;
            w.at = {a.x + (b.x - a.x) * k, a.y, a.z + (b.z - a.z) * k};
            w.yaw = face_towards(a, b);
            w.pose = pose_walking(std::fmod(u / stride_time, 1.0f), person_height(look));
            w.walking = true;
        } else {  // stopped at the corner, looking the car over
            w.at = b;
            w.yaw = face_towards(b, car.centre);
            w.pose = pose_standing(t, seed);
        }
        return w;
    }
    w.at = c[0];
    w.yaw = face_towards(c[0], car.centre);
    w.pose = pose_standing(t, seed);
    return w;
}

}  // namespace gh
