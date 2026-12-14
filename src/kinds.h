// Vehicle types (Enhanced): what makes a car a car and a bike a bike, kept as data so a new type (ATV, go-kart,
// trailer, tow truck...) is a file in data/kinds/ and a starter model instead of new code in many places.
// "car" and "bike" are built in with the values the game used before, so a pack without kinds/ plays the same.
// car.json "kind" names a type; one this game doesn't know reads as a car.
#pragma once

#include <array>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "assets.h"
#include "cardef.h"

namespace gh {

// How big a type is: the lot spot, the workshop bay and how far the camera starts (A3).
enum class SizeClass { small = 0, normal = 1, large = 2, xlarge = 3 };
SizeClass size_class_from(const std::string& s);
const char* size_class_name(SizeClass s);
// Camera distance and lot spacing next to a normal car (1.0).
float size_class_scale(SizeClass s);

// A set of shipped vehicles inside a type (cars/index.json "set"): it takes this share of the type's random jobs and
// auctions when installed, however many it holds; the vehicles in no set get the rest (the 2002-2010 cars: "2000s").
struct KindSet {
    std::string id;
    float share = 0;
    int id_first = -1, id_last = -1;  // the save ids its vehicles use
};

// The parts every vehicle of a type should have (data/kinds "standard", Fett's full-parts rule): rows of
// [label, regex, library part id?]; the regex (any case, searched in part names) must match a stock part for a
// stock row and an aftermarket part for an upgrade row; min_upgrades distinct aftermarket parts in all.
struct StandardRow { std::string label, regex, lib; };
struct StandardKit {
    int min_upgrades = 0;
    std::vector<StandardRow> stock, upgrades;
    bool empty() const { return stock.empty() && upgrades.empty() && min_upgrades == 0; }
};

struct KindProfile {
    std::string id = "car";        // car.json "kind"
    std::string label = "Car";     // shown in the Model Creator's New list and the editor
    std::string noun = "car";      // customer text: "the whole car"
    VehicleKind base = VehicleKind::car;  // the built-in behavior it borrows (bike: stand, frame tints, badges)
    float lean = 0;                // radians a parked one leans (bikes on the kickstand); 0 = stands level
    std::array<float, 5> labor{1, 1, 1, 1, 1};  // the labor part of a job's fee times this, by skill level (economy I2)
    float share = 0;               // part of random jobs and auctions when installed (cars: what is left)
    // Seasons (tractors: busy at planting and harvest, quiet in winter): the share for each month 1-12 by the PC's
    // clock, in place of share (empty: share all year). json "share_by_month": [12 numbers].
    std::vector<float> share_by_month;
    float share_in(int month) const {  // month 1-12 (0: unknown: share)
        return month >= 1 && month <= 12 && share_by_month.size() == 12 ? share_by_month[size_t(month - 1)] : share;
    }
    int id_first = -1, id_last = -1;  // ids shipped vehicles of this type use (-1: none set)
    std::array<int, 2> parts{30, 73}, bolts{30, 73};  // a typical one: MAKE CAR's job-length report
    std::string tires = "car";     // tire and rim family: parts of one family never fit another (A8)
    std::string prices = "car";    // which price and bolt suggestions new parts get ("car" or "bike")
    SizeClass size = SizeClass::normal;
    float length = 315;            // a typical one's length in game units (blueprints are drawn this long)
    std::vector<std::string> engines;  // engine sounds offered (empty: all)
    std::string starter;           // model file for New (in the pack's kinds/ folder); empty: built-in car / bike
    // More starters, one NEW list row each ("ATV: Side-by-side"): {label, model file in kinds/}. For bikes they
    // come after the built-in bike starters; for other types they replace the single starter row.
    std::vector<std::pair<std::string, std::string>> starters;
    std::vector<std::string> decal_spots;  // where decals may go (A7); empty: anywhere, as the original game
    bool hitch = false;  // A4: one of these needs a hitch marked (a trailer's coupler): the Model Creator's check says so
    bool engine = true;            // has an engine (a trailer doesn't: no engine block or starter needed, no start sound)
    bool interior = false;         // has an inside: the Workshop shows an INTERIOR tab for the marked pieces (campers, RVs, cars, semis)
    StandardKit standard;          // the standard parts list (empty: no check)
    int tri_budget = 60000;        // A3: triangles a made one should stay within (the Model Creator's meter, model check)
    // E1: the workshop's ENGINE, BODY and RUNNING GEAR tabs renamed for this type ("" = the original words). The
    // pictures come from tools/skins/make_kind_tabs.py; classic art has only the tabs' own letters
    // (A B C D E G I L M N O P R T U Y), so the pack build stops on any other.
    std::array<std::string, 3> tabs;
    std::vector<KindSet> sets;     // shipped sets with their own share of this type's picks (cars: the 2000s cars)
};

// The types: built-in car and bike, then data/kinds/*.json from the pack (a file with a built-in id replaces it).
void load_kind_profiles(const AssetPack& pack);
void reset_kind_profiles();  // back to the two built in (tests)
void set_kind_profile_for_tests(const KindProfile& k);  // adds or replaces one type (tests)
const std::vector<KindProfile>& kind_profiles();
// The profile for a "kind" string ("" or unknown: car).
const KindProfile& kind_profile(const std::string& id);
// The pack picture of a renamed tab: gfx/Gfx24/tabs/<slot>_<word>_{up,dn}.png (word lower case, spaces as _).
std::string kind_tab_picture(const std::string& slot, const std::string& word, bool down);
// A vehicle's profile (a def given only kind = bike reads as the bike type).
inline const KindProfile& kind_profile(const CarDef& def) {
    return kind_profile(def.kind_id.empty() || def.kind_id == "car" ? std::string(vehicle_kind_name(def.kind)) : def.kind_id);
}
bool kind_profile_from_json(const nlohmann::json& j, KindProfile& out, std::string& error);
nlohmann::json kind_profile_to_json(const KindProfile& k);

// "the whole car" -> "the whole <noun>" (and "your car" etc.) for a job's customer text.
std::string with_noun(std::string text, const KindProfile& k);

// Engine sound types the game knows (A6): data/sound/engines.json in the pack, else the built-in list.
struct EngineType { std::string id, label; };
const std::vector<EngineType>& engine_list(const AssetPack* pack = nullptr);

// Tires and wheels: the family a part belongs to from its car's type. Parts carry it as "fits_kinds".
// A7: may a decal go on this mesh? The vehicle's own car.json "decal_spots" (exact meshes), else its type's
// (words a mesh name must hold, any case: "tank", "fender"), else anywhere.
bool decal_spot_ok(const CarDef& def, const std::string& node);
bool kinds_match(const std::vector<std::string>& fits, const std::string& kind);

}  // namespace gh
