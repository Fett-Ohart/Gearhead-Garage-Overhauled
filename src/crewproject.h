// Enhanced shop growth F5: the crew project. The whole crew pools their spare time (any hire whose bay has no
// customer job and who has no flip going) on one big restoration of a car from your lot, such as a rare classic,
// for a big auction payday. The parts are paid up front, it takes a long time, and the car stays tied up until it's
// done; then every part on it is like new. State: Mechanic::crew["project"].
#pragma once

#include <string>

namespace gh {
struct Mechanic;
}

namespace gh::crewproject {

struct Project {
    int car = -1;  // the lot car's career number (OwnedCar.career_num)
    std::string name;
    float cost = 0, need = 0, done = 0;
    bool ready = false;
};
bool running(const Mechanic& m);
Project get(const Mechanic& m);
// Seconds of crew time for a car with this many worn-part steps (each condition step below perfect).
float seconds_for(int steps);
// Starts it: the parts come off your cash. false: one is already going, or the cash isn't there.
bool start(Mechanic& m, int car, const std::string& name, float cost, int steps);
// One second of shop time with `hands` hires free to help. Returns a news line when it's done ("" otherwise).
std::string tick(Mechanic& m, int hands);
// Progress 0..1.
float progress(const Project& p);
// The restored car is back in your hands (main sets its parts like new): the project ends.
void finish(Mechanic& m);
// The car went (sold, scrapped): the project is dropped, the parts money is gone.
void drop(Mechanic& m);

}  // namespace gh::crewproject
