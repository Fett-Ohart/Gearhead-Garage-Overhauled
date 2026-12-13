// Remodel helper (no window): the same steps as Model Creator > OPEN "Official: <car>" and MAKE CAR.
//   gh_remodel export <assets> <car folder> <model.json>   official car -> Model Creator model file
//   gh_remodel make <assets> <model.json> <custom root>    model file -> <custom root>/hd/cars/<car>/ (Enhanced model)
//   gh_remodel starter <assets> <bike type 0-6> <model.json>   a Model Creator NEW bike starter (gh::bike_starter_names)
//   gh_remodel car <assets> <model.json> <custom root>     MAKE CAR for a new model (one car per trim) into
//                                                          <custom root>/cars/, with the job-length check; GH_TRIS=1
//                                                          also lists the triangles of each part; the model's
//                                                          "library" parts (tyres and rims) are fitted to each car
// The custom root is <userdata>/custom. Model files can be opened and changed in the Model Creator as usual.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

#include "assets.h"
#include "modeler.h"
#include "u8path.h"
#include "editor.h"
#include "kinds.h"
#include <functional>
#include <map>

int main(int argc, char** argv) {
    if (argc != 5) { std::fprintf(stderr, "usage: gh_remodel export|make <assets> <a> <b>\n"); return 2; }
    const std::string mode = argv[1];
    gh::AssetPack pack;
    if (!pack.open(argv[2])) { std::fprintf(stderr, "no asset pack at %s\n", argv[2]); return 1; }
    gh::load_kind_profiles(pack);  // the pack's vehicle types (data/kinds), so a camper or a semi keeps its "kind"
    std::string err;
    gh::ModelDoc doc;
    if (mode == "starter") {
        doc = gh::starter_bike(std::atoi(argv[3]));
        std::ofstream(argv[4]) << gh::model_to_json(doc).dump();
        std::printf("%zu pieces\n", doc.pieces.size());
        return 0;
    }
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
    if (mode == "car") {
        std::ifstream in(argv[3]);
        nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
        if (j.is_discarded() || !gh::model_from_json(j, doc, err)) { std::fprintf(stderr, "bad model: %s\n", err.c_str()); return 1; }
        if (!gh::resolve_piece_pictures(doc, gh::u8str(gh::u8path(argv[3]).parent_path())))
            std::fprintf(stderr, "warning: a picture beside the model can't be read\n");
        const gh::OfficialStats stats = gh::official_stats(pack);
        const int trims = int(doc.trims.size());
        std::vector<std::string> taken;
        for (int t = trims ? 0 : -1; t < trims; ++t) {
            const gh::ModelDoc d = gh::doc_for_trim(doc, t);
            const std::string folder = gh::custom_folder_name(d.name, taken);
            taken.push_back(folder);
            std::string report;
            if (!gh::write_model_car(d, argv[4], folder, 1000 + int(std::hash<std::string>{}(folder) % 8000), err, &stats, &report, &pack)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
            std::printf("%s: %zu triangles, %s\n", folder.c_str(), gh::model_triangles(d), report.c_str());
            if (std::getenv("GH_TRIS")) {
                std::map<std::string, size_t> per;
                for (const auto& p : d.pieces) {
                    size_t n = 0;
                    for (const auto& l : gh::piece_triangles(p)) n += l.size() / 3;
                    per[gh::piece_node(p)] += n;
                }
                for (const auto& [k, n] : per) std::printf("  %6zu %s\n", n, k.c_str());
            }
        }
        return 0;
    }
    std::fprintf(stderr, "unknown mode %s\n", mode.c_str());
    return 2;
}
