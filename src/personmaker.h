// G6 Person maker (Enhanced, Model Creator NEW "Person"): build a 3D person from the people builder's recipe
// (people.h PersonLook) row by row: who they are, build, face, hair, hat, clothes and their colors, and where they
// show up (the auction crowd, crew ads, or both). Kept in <userdata>/people/<stem>.json, one recipe each, in the
// people.json format (so the faces painter and the talk system read the same keys).
#pragma once
#include <string>
#include <vector>

#include "model.h"
#include "people.h"

namespace gh {

struct PersonRow { std::string id, label, value; };
// The rows the maker shows for p, top to bottom (men get a beard row, women earrings first).
std::vector<PersonRow> person_rows(const PersonLook& p);
// Steps the row's value to the next (dir +1) or the one before (dir -1); "random" rolls a new look keeping the
// name and where they show up. seed: for "random" and "name". false if the row is unknown.
bool person_step(PersonLook& p, const std::string& id, int dir, uint32_t seed = 0);
// Their name (extra "name"; "" if none) and where they show up: extra "roles" holds "crowd" and/or "crew".
std::string person_name(const PersonLook& p);
bool person_in_crowd(const PersonLook& p);
bool person_in_crew(const PersonLook& p);
// A fresh person: a crowd extra's look (person_look(seed)) with a made-up name, shown in the auction crowd.
PersonLook new_own_person(uint32_t seed);
// The person standing, at the Model Creator's scale (car units, feet on the ground at kGroundY, facing +x like a
// car's front), as one plain model (the pose is baked in).
Model person_display_model(const PersonLook& p);
// Saved people: <dir>/<stem>.json. Loading skips bad files.
bool save_own_person(const std::string& dir, const std::string& stem, const PersonLook& p, std::string& error);
bool load_own_person(const std::string& dir, const std::string& stem, PersonLook& out, std::string& error);
std::vector<std::string> own_people_files(const std::string& dir);         // stems, sorted
std::vector<PersonLook> own_crowd_people(const std::string& dir);          // the saved ones marked for the crowd

}  // namespace gh
