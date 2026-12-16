#pragma once
// New Design: the Diorama wall map (R10). A hand-drawn town map on a wood board over the whole screen: every place
// you can go, "you are here", paper tags with news (a job due, a buyer, sale day, new wrecks), places not open yet as
// pencil sketches, weather and time in a corner. Opened with G (key "map") or the framed map on the Workshop wall.
// Drawn on the 854x480 design canvas with the kit (ndkit.h); main.cpp fills a MapView and routes clicks.

#include "ndkit.h"

#include <string>
#include <vector>

namespace gh::nd {

constexpr SDL_FRect kMapBoard{27, 43, 800, 420};   // the wood board
constexpr SDL_FRect kMapPaper{40, 56, 774, 394};   // the map inside it
constexpr SDL_FRect kWallMap{406, 91, 80, 59};     // the framed map on the Workshop wall (in the view)
constexpr SDL_FRect kWallMapLot{516, 72, 80, 59};  // on the Car Lot: the lot office's map, top right of the view

struct MapPlace {
    std::string id;       // "workshop", "catalog", "carlot", "truckyard", "junkyard", "auction", "storeroom"
    std::string name;     // "Car Lot"
    std::string line;     // under the name when pointed at ("3 new wrecks")
    bool here = false;    // you are here
    bool locked = false;  // a pencil sketch: not open yet (line says how)
    bool news = false;    // the red pin: something new there
    bool shut = false;    // can't go there right now (the Workshop's button for it is grayed out)
    std::string banner;   // a little sign on the building ("SALE SAT")
};

struct MapTag {
    std::string text;     // handwriting, '\n' splits lines
    std::string place;    // the place it's pinned near
};

struct MapView {
    std::vector<MapPlace> places;
    std::vector<MapTag> tags;
    std::string weather;  // "Overcast · Day 12, 3:40 PM"
    std::string hot;      // the place under the pointer
    bool pad = false;     // controller hints instead of mouse hints
};

// Where a place sits on the map (its picture's center) and the rectangle that picks it.
SDL_FPoint map_spot(const std::string& id);
SDL_FRect map_hit_rect(const std::string& id);

void draw_map(Kit& k, const MapView& v);
// The place under p (canvas units), "close" outside the board, or "" for the map itself.
std::string map_hit(const MapView& v, SDL_FPoint p);

// The framed map on the Workshop wall (hot = pointed at).
void draw_wall_map(Kit& k, bool hot, SDL_FRect r = kWallMap);

}  // namespace gh::nd
