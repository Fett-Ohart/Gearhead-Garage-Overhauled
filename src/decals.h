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
    std::string unlock;     // 1106 (ours): kept out of the catalog until the mechanic has this unlock key
    bool added = false;     // from the Enhanced pack (decals/extra), not the original game
    std::string section;    // Enhanced catalog section (1107 for added ones; worked out for the originals)
};

// The Enhanced catalog's sections in page order, with their bookmark labels.
struct DecalSection { const char* key; const char* label; };
const std::vector<DecalSection>& decal_sections();
int decal_section_index(const std::string& key);  // its place in decal_sections(), or the last one

std::vector<DecalDef> load_decals(const AssetPack& pack);  // sorted by id
const DecalDef* find_decal(const std::vector<DecalDef>& all, int id);
// The packs the catalog sells to this mechanic: the original ones, plus (Enhanced) the added ones that need no
// unlock or whose unlock key is in `unlocks`.
// Enhanced: sorted by section, then id.
std::vector<DecalDef> decals_on_sale(const std::vector<DecalDef>& all, const std::vector<std::string>& unlocks, bool enhanced);
// The first catalog slot (0-based) of each section in a list from decals_on_sale; -1 when a section is empty.
std::vector<int> section_starts(const std::vector<DecalDef>& sale);

// A mechanic's stickers left (MECH_DECAL: DECAL_ID + DECAL_COPIES).
struct OwnedDecal { int id = -1; int copies = 0; };
void add_decals(std::vector<OwnedDecal>& have, int id, int copies);
bool use_decal(std::vector<OwnedDecal>& have, int id);  // one copy used up; false when none left

}  // namespace gh
