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
    void set_tab(int t) { tab = t; spread = 0; find.clear(); }
    // Where entry `slot` (0 .. 2*kRowsPerPage-1 on the open pages) is drawn: left page first.
    static SDL_FRect row_rect(int slot);
    // The part under the point on the open pages, or nullptr.
    const PartDef* at(const CarDef& car, float x, float y) const;
    static float price(const PartDef& d) { return d.cost_max; }
};

}  // namespace gh
