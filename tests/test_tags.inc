#include "tags.h"

TEST(tags_numbers) {
    // Spot checks against the converted files (formats.md): parts, materials, meshes, saves.
    CHECK(gh::tag::CD_PARTDATA == 206);
    CHECK(gh::tag::PD_NAME == 301 && gh::tag::PD_CUSTOM == 302 && gh::tag::PD_MUTEXCSET == 309);
    CHECK(gh::tag::MAT_TEXINDEX1 == 608 && gh::tag::MESH_POLY == 709 && gh::tag::POLY_MATINDEX == 806);
    CHECK(gh::tag::MECHANIC == 102 && gh::tag::MECH_NAME == 1401 && gh::tag::MECH_CASH == 1403);
}

TEST(tags_in_car_json) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    auto car = p.load_json("cars/Mustang/car.json");
    if (!car) { CHECK(false); return; }
    // Every part record starts with its id and name.
    const auto& rec = (*car)["parts"][0]["record"];
    CHECK(rec[0]["tag"] == gh::tag::PD_ID);
    CHECK(rec[1]["tag"] == gh::tag::PD_NAME);
    CHECK(rec[1]["value"] == "V8 Block");
}
