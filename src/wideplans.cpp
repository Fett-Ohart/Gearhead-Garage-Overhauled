#include "wideplans.h"

namespace gh {

namespace {

// The header (title, mechanic, screen name) and the line under it with the Go Back button.
WideBand top() { return {0, 40, {{305, 214, 303, 333}}}; }
WideBand line(float x, float sx0, float sx1) { return {40, 82, {{x, 214, sx0, sx1}}}; }

WidePlan workshop() {
    WidePlan p;
    p.bands = {top(),
               {40, 82, {{131, 71, 126, 137}, {236, 71, 231, 242}, {322, 72, 317, 328}}},  // the four tabs spread out
               {82, 480, {{300, 214, 86, 300}}}};
    p.grow = {{5, 85, 380, 257}, kWorkshopBin, kWorkshopTallView};  // tall: Parts Bin folded away
    return p;
}
WidePlan carlot() {
    WidePlan p;
    p.bands = {top(), line(318, 300, 330), {82, 390, {{300, 214, 100, 300}}},
               {390, 450, {{176, 71, 170, 182}, {314, 71, 304, 324}, {451, 72, 441, 461}}},  // the four boxes
               {450, 480, {{230, 107, 200, 230}, {410, 107, 410, 440}}}};                   // For Sale stays centered
    p.grow = {{83, 97, 465, 288}};
    return p;
}
WidePlan auction() {
    WidePlan p;
    // the rail and chairs under the view: room put in either side of the rail's middle lamp (between the painted
    // chair groups), so the lamp stays under the middle of the wider view
    p.bands = {top(), line(322, 320, 332), {82, 285, {{300, 214, 100, 300}}}, {285, 480, {{205, 107, 185, 205}, {340, 107, 300, 320}}}};
    p.grow = {{12, 95, 500, 190}};
    return p;
}
WidePlan junkyard() {
    WidePlan p;
    p.bands = {top(), line(318, 300, 330), {82, 480, {{300, 214, 100, 300}}}};
    p.grow = {{51, 95, 418, 252}, kJunkyardBin};
    return p;
}
WidePlan signin() {
    WidePlan p;  // the Mechanic column takes the room
    p.bands = {{0, 135, {{410, 214, 400, 432}}}, {135, 460, {{250, 214, 135, 185}}}, {460, 480, {{300, 214, 300, 340}}}};
    return p;
}


// Car Editor and Model Creator (drawn by our code on a plain page): the 3D view and the box under it grow,
// the lists on the right move over, and the button row along the bottom moves right with them.
WidePlan editor() {
    WidePlan p;
    p.bands = {{0, 440, {{300, 214, 296, 304}}}, {440, 480, {{96, 214, 0, 6}}}};
    p.grow = {{10, 44, 400, 250}, {10, 300, 400, 138}};
    return p;
}

}  // namespace

const WidePlan* wide_plan(const std::string& screen) {
    static const WidePlan ws = workshop(), cl = carlot(), au = auction(), jy = junkyard(), si = signin(), ed = editor();
    if (screen == "editor" || screen == "modeler") return &ed;
    if (screen == "workshop") return &ws;
    if (screen == "carlot" || screen == "truckyard") return &cl;  // the Truck Yard uses the car lot's frame
    if (screen == "auction") return &au;
    if (screen == "junkyard") return &jy;
    if (screen == "signin") return &si;
    return nullptr;
}

}  // namespace gh
