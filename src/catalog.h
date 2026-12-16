// The parts catalog (Catalog/catalog.cpp in the original): a book of new parts for the car in the
// workshop, one tab per region. A new part costs its COSTMAX, arrives in perfect condition and goes
// into the parts bin.
#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include "cardef.h"

namespace gh {

class Catalog {
public:
    static constexpr int kRowsPerPage = 8;
    int tab = 1;   // Region (1 engine, 2 body, 3 running gear); 4 = decals
    int spread = 0;  // which pair of pages is open (0 = first)
    std::string find;  // Enhanced search: when set, the pages list every part whose name holds it, from all tabs

    // Parts on the current tab, in the car's own order.
    std::vector<const PartDef*> entries(const CarDef& car) const;
    int spreads(const CarDef& car) const;  // number of page pairs (at least 1)
    void turn(const CarDef& car, int by);  // next / previous pair of pages, kept in range
    void set_tab(int t) { tab = t; spread = 0; find.clear(); packages = false; }
    // Where entry `slot` (0 .. 2*kRowsPerPage-1 on the open pages) is drawn: left page first.
    static SDL_FRect row_rect(int slot);
    // The part under the point on the open pages, or nullptr.
    const PartDef* at(const CarDef& car, float x, float y) const;
    static float price(const PartDef& d) { return d.cost_max; }
    // Enhanced Catalog packages (parts pick K1): the book lists named bundles of this car's parts instead.
    bool packages = false;
};

// K1: a named bundle of a vehicle's parts sold together at kPackageDiscount off (Street, Show, Work, the duty and era
// kits). Each role is a name pattern (searched, case ignored); a package is offered when its first role and at
// least one more are on the car.
struct Package {
    int index = -1;            // in package_list(), saved with a customer's package wish (Job::Extra b)
    std::string name;          // "Street Package"
    std::vector<int> parts;    // the car's parts in it, one per mutex group
};
constexpr float kPackageDiscount = 0.10f;
const std::vector<std::pair<std::string, std::vector<std::string>>>& package_list();  // name, role patterns (regex)
std::vector<Package> packages_for(const CarDef& car);
std::string package_name(int index);

// B2 part grades (Enhanced Catalog): the same part in Budget, Factory or Performance grade. The grade lives in the
// part's price wiggle (FittedPart / OwnedPart), so every save, bin, shelf and lot copy keeps it: a Budget part is worth
// about 60% of a Factory one when sold or in a car's value, a Performance part about 130%.
enum class Grade { budget, factory, performance };
Grade grade_of(float wiggle);                 // <= -0.3 budget, >= 0.2 performance, else factory
const char* grade_name(Grade g);              // "Budget", "Factory", "Performance"
float grade_price(Grade g);                   // what it costs against the Catalog price: 0.6, 1, 1.4
float grade_wiggle(Grade g, float r01);       // a bought part's wiggle: -0.44..-0.36, -0.1..0.1, 0.26..0.34
int grade_wear(Grade g, float r01);           // condition steps a wear hit (a day on the road) takes: 1-2, 1, 0-1
}  // namespace gh
