// Enhanced look 3 material tags: what a model part is made of (paint, chrome, glass ...), which decides how the look 3
// engine shades it (shaders/look3.frag SURF_*). A part's tag comes from its model file when it has one (the Model
// Creator's finish picker writes it: glTF material extras "gh_material"), else it is guessed from the material and
// node names and the part's color. Original mode ignores tags.
#pragma once
#include <string>

namespace gh {

struct DrawPart;

enum class Material : int { plain = 0, paint = 1, chrome = 2, metal = 3, glass = 4, rubber = 5, plastic = 6, glow = 7, felt = 8 };
constexpr int kMaterialKinds = 9;  // felt: the 3D customer faces (soft fabric sheen, fibers), never guessed

// "plain", "paint", "chrome" ... (the names model files and the Model Creator use); "auto" for none
const char* material_name(Material m);
// Parses a name (also a few synonyms: "mirror", "window", "tire", "tyre", "trim", "lens"); false if unknown or "auto".
bool material_from_name(const std::string& name, Material& out);
// Player-facing label for the Model Creator's finish picker ("Chrome", "Glass" ...).
const char* material_label(Material m);

// The tag a part is drawn with: its own (DrawPart::material_tag) or the guess.
Material part_material(const DrawPart& p);
// The guess alone, from names and color.
Material guess_material(const DrawPart& p);

}  // namespace gh
