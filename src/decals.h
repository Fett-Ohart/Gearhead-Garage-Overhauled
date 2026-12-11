// Decals (Decals/globdecal.cpp in the original): stickers sold in packs in the catalog's Decals tab and
// stuck onto the car's paint texture. Each pack in decals/<group>/<group>.dpk.json.
#pragma once

#include <string>
#include <vector>

#include "assets.h"

namespace gh {

struct DecalDef {
    int id = -1;            // DECAL_ID (1100)
    std::string name;       // 1101
    float price = 0;        // 1102: for a pack
    bool recolor = false;   // 1103: white stickers take the chosen paint colour
    int copies = 1;         // 1104: how many come in a pack
    std::string image;      // pack-relative picture; black = see-through
};

std::vector<DecalDef> load_decals(const AssetPack& pack);  // sorted by id
const DecalDef* find_decal(const std::vector<DecalDef>& all, int id);

// A mechanic's stickers left (MECH_DECAL: DECAL_ID + DECAL_COPIES).
struct OwnedDecal { int id = -1; int copies = 0; };
void add_decals(std::vector<OwnedDecal>& have, int id, int copies);
bool use_decal(std::vector<OwnedDecal>& have, int id);  // one copy used up; false when none left

}  // namespace gh
