// Remodel helper (no window): the same steps as Model Creator > OPEN "Official: <car>" and MAKE CAR.
//   gh_remodel export <assets> <car folder> <model.json>   official car -> Model Creator model file
//   gh_remodel make <assets> <model.json> <custom root>    model file -> <custom root>/hd/cars/<car>/ (Enhanced model)
// The custom root is <userdata>/custom. Model files can be opened and changed in the Model Creator as usual.
#include <cstdio>
#include <fstream>
#include <string>

#include "assets.h"
#include "modeler.h"

int main(int argc, char** argv) {
    if (argc != 5) { std::fprintf(stderr, "usage: gh_remodel export|make <assets> <a> <b>\n"); return 2; }
    const std::string mode = argv[1];
    gh::AssetPack pack;
    if (!pack.open(argv[2])) { std::fprintf(stderr, "no asset pack at %s\n", argv[2]); return 1; }
    std::string err;
    gh::ModelDoc doc;
    if (mode == "export") {
        if (!gh::model_from_car(pack, argv[3], doc, err, true)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        std::ofstream(argv[4]) << gh::model_to_json(doc).dump();
        std::printf("%zu pieces, %zu triangles\n", doc.pieces.size(), gh::model_triangles(doc));
        return 0;
    }
    if (mode == "make") {
        std::ifstream in(argv[3]);
        nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
        if (j.is_discarded() || !gh::model_from_json(j, doc, err)) { std::fprintf(stderr, "bad model: %s\n", err.c_str()); return 1; }
        gh::load_model_images(pack, doc, true);
        size_t tris = 0;
        if (!gh::write_remodel(doc, pack, argv[4], err, &tris)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        std::printf("wrote remodel of %s: %zu triangles\n", doc.source_car.c_str(), tris);
        return 0;
    }
    std::fprintf(stderr, "unknown mode %s\n", mode.c_str());
    return 2;
}
