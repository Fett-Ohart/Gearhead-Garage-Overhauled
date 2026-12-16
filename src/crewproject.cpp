#include "crewproject.h"

#include <algorithm>

#include <nlohmann/json.hpp>

#include "mechanic.h"

namespace gh::crewproject {

using nlohmann::json;

bool running(const Mechanic& m) { return m.crew.is_object() && m.crew.contains("project") && m.crew["project"].is_object(); }

Project get(const Mechanic& m) {
    Project p;
    if (!running(m)) return p;
    const json& j = m.crew["project"];
    p.car = j.value("car", -1);
    p.name = j.value("name", std::string());
    p.cost = j.value("cost", 0.0f);
    p.need = j.value("need", 0.0f);
    p.done = j.value("done", 0.0f);
    p.ready = j.value("ready", false);
    return p;
}

float seconds_for(int steps) { return std::max(600.0f, float(steps) * 150.0f); }

bool start(Mechanic& m, int car, const std::string& name, float cost, int steps) {
    if (running(m) || car < 0 || m.cash < cost) return false;
    m.cash -= cost;
    if (!m.crew.is_object()) m.crew = json::object();
    m.crew["project"] = {{"car", car}, {"name", name}, {"cost", cost}, {"need", seconds_for(steps)}, {"done", 0.0f}, {"ready", false}};
    return true;
}

std::string tick(Mechanic& m, int hands) {
    if (!running(m) || hands <= 0) return {};
    json& j = m.crew["project"];
    if (j.value("ready", false)) return {};
    const float done = j.value("done", 0.0f) + float(hands);
    j["done"] = done;
    if (done < j.value("need", 1.0f)) return {};
    j["ready"] = true;
    return "The crew finished the " + j.value("name", std::string("project")) +
           ": every part on it is like new. It's in your Car Lot, ready for the Auction.";
}

float progress(const Project& p) { return p.need > 0 ? std::clamp(p.done / p.need, 0.0f, 1.0f) : 0.0f; }

void finish(Mechanic& m) {
    if (running(m)) m.crew.erase("project");
}
void drop(Mechanic& m) { finish(m); }

}  // namespace gh::crewproject
