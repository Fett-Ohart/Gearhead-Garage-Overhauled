// G2 hauling road map (semis thread): a paper road map of the made-up towns the loads run between, with each rig's
// route as a pencil line and a pin where it is today. The paper (roads, rivers, town dots) is drawn here as an
// image once; main.cpp draws it as a card over the screen and writes the town names, lines and pins on top.
#pragma once

#include <string>
#include <vector>

#include "assets.h"

namespace gh::haulmap {

// Where a town sits on the map, 0..1 across and down. Home (the shop) is Millbrook. Unknown names sit at home.
struct Spot { float x = 0.5f, y = 0.5f; };
Spot town(const std::string& name);
const std::vector<std::string>& towns();
// The highways drawn on the paper, as town index pairs.
const std::vector<std::pair<int, int>>& roads();
// The paper map, w x h pixels: aged paper, folds, a river, gray highways, red town dots.
Image paper(int w, int h);
// Where a rig is on a trip: home -> from -> to -> home, `t` 0..1 of the whole trip.
Spot along(const std::string& from, const std::string& to, float t);

}  // namespace gh::haulmap
