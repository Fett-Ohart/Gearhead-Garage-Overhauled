#!/usr/bin/env python3
"""Writes data/perf/vehicles.json: our own believable performance figures for every shipped vehicle (Enhanced).
Each vehicle: class, hp (factory horsepower; -1 no engine), handling, looks, comfort (0-100 internal scores the game shows
as 1-5 stars; comfort -1 = not shown). Figures sit in a sensible range for the class and differ within it by engine,
size, weight and era (Fett 2026-12-13: our own numbers, never the same for a whole class). The 14 original cars keep
their real factory hp (upgrades.cpp table) and get only the star starting points here."""
import json, os, sys

# folder: (class, hp, handling, looks, comfort)
V = {
 # 14 originals (hp -> 0 = keep the built-in factory figure)
 "Mustang": ("muscle", 0, 58, 72, 40), "torino": ("muscle", 0, 52, 66, 45), "tbird": ("luxury", 0, 48, 74, 70),
 "cammod": ("muscle", 0, 60, 64, 35), "f150": ("truck", 0, 34, 50, 35), "F350": ("truck", 0, 28, 46, 35),
 "bronco": ("suv", 0, 38, 56, 30), "escort": ("economy", 0, 50, 36, 40), "fairmont": ("family", 0, 44, 38, 50),
 "ecoline": ("van", 0, 26, 38, 45), "cab": ("family", 0, 40, 52, 55), "Indycar": ("race", 0, 96, 70, -1),
 "dbuggy": ("special", 0, 70, 62, -1), "santa": ("special", 0, 40, 80, 60),
 # 2000s cars
 "scion_xb": ("economy", 108, 48, 42, 48), "honda_civic": ("economy", 140, 58, 50, 50),
 "chevrolet_cobalt": ("economy", 145, 52, 44, 46), "toyota_prius_2004": ("economy", 76, 40, 40, 56),
 "chevrolet_hhr": ("economy", 143, 46, 48, 50), "vw_jetta_2002": ("economy", 115, 54, 46, 52),
 "mini_cooper_2002": ("economy", 118, 66, 62, 42), "dodge_caliber_2007": ("economy", 148, 46, 40, 48),
 "toyota_corolla_2003": ("economy", 126, 50, 40, 52), "ford_focus_2002": ("economy", 130, 56, 44, 46),
 "pontiac_sunfire_2003": ("economy", 138, 44, 38, 42), "mazda3_2004": ("economy", 160, 60, 52, 48),
 "nissan_sentra_2007": ("economy", 135, 50, 42, 50), "chrysler_pt_cruiser": ("economy", 150, 44, 54, 52),
 "toyota_camry_2007": ("family", 158, 48, 46, 62), "honda_accord_2003": ("family", 160, 54, 48, 60),
 "ford_fusion_2006": ("family", 164, 52, 46, 58), "chevrolet_malibu_2004": ("family", 170, 48, 42, 56),
 "nissan_altima_2002": ("family", 175, 54, 46, 56), "ford_taurus_2002": ("family", 155, 46, 38, 60),
 "hyundai_sonata_2006": ("family", 162, 46, 42, 60), "chevrolet_impala": ("family", 211, 48, 44, 62),
 "crown_victoria_sedan": ("luxury", 224, 42, 46, 66), "crown_victoria_police": ("luxury", 244, 50, 48, 50),
 "crown_victoria_taxi": ("luxury", 218, 40, 44, 54), "chrysler_300": ("luxury", 250, 50, 62, 70),
 "ford_thunderbird_2002": ("luxury", 252, 50, 70, 66), "subaru_wrx_2002": ("sports", 227, 76, 60, 44),
 "mazda_mx5_2006": ("sports", 170, 82, 66, 36), "chevrolet_corvette_2005": ("sports", 400, 84, 78, 46),
 "ford_gt_2005": ("sports", 550, 90, 88, 34), "plymouth_prowler_2002": ("sports", 253, 72, 80, 32),
 "pontiac_firebird_2002": ("muscle", 310, 64, 66, 40), "pontiac_firebird_ttop": ("muscle", 310, 64, 69, 42), "ford_mustang_2005": ("muscle", 300, 62, 70, 44),
 "ford_mustang_2003": ("muscle", 260, 58, 62, 42), "dodge_charger_2006": ("muscle", 340, 56, 68, 56),
 "dodge_challenger_2008": ("muscle", 425, 60, 76, 50), "chevrolet_camaro_2010": ("muscle", 426, 66, 74, 46),
 "pontiac_gto_2004": ("muscle", 350, 62, 58, 52), "chevrolet_ssr": ("muscle", 296, 46, 72, 40),
 "jeep_wrangler": ("suv", 202, 36, 58, 34), "hummer_h2": ("suv", 316, 26, 64, 54),
 "ford_explorer_2002": ("suv", 210, 34, 44, 56), "chevrolet_tahoe_2007": ("suv", 320, 32, 52, 62),
 "toyota_fj_cruiser": ("suv", 239, 38, 62, 44), "ford_escape_2005": ("suv", 153, 44, 40, 52),
 "chevy_trailblazer_2002": ("suv", 270, 34, 42, 56), "ford_expedition_2003": ("suv", 260, 30, 46, 64),
 "jeep_grand_cherokee_2005": ("suv", 330, 40, 52, 60), "jeep_liberty_2002": ("suv", 205, 38, 46, 48),
 "toyota_4runner_2003": ("suv", 245, 40, 48, 56), "dodge_durango_2004": ("suv", 335, 34, 48, 58),
 "honda_crv_2007": ("suv", 166, 46, 44, 58), "toyota_rav4_2006": ("suv", 179, 48, 44, 56),
 "chevrolet_equinox_2005": ("suv", 185, 42, 40, 56), "honda_pilot_2009": ("suv", 250, 42, 42, 64),
 "toyota_highlander_2008": ("suv", 268, 44, 44, 64), "ford_edge_2007": ("suv", 265, 46, 48, 62),
 "subaru_forester_2003": ("suv", 212, 56, 44, 52), "chevrolet_traverse_2009": ("suv", 281, 40, 46, 66),
 "jeep_patriot_2007": ("suv", 158, 42, 42, 46), "chevrolet_avalanche_2002": ("truck", 285, 32, 48, 56),
 "ford_f150_2004": ("truck", 300, 34, 50, 54), "chevrolet_silverado": ("truck", 315, 34, 50, 54),
 "dodge_ram_2003": ("truck", 345, 32, 54, 52), "toyota_tacoma_2005": ("truck", 236, 40, 48, 48),
 "ford_f250_super_duty": ("truck", 325, 26, 52, 50), "toyota_tundra_2007": ("truck", 381, 34, 50, 56),
 "ford_ranger_2004": ("truck", 143, 42, 40, 40), "chevrolet_colorado_2004": ("truck", 175, 40, 40, 44),
 "dodge_dakota_2005": ("truck", 210, 38, 42, 46), "nissan_frontier_2005": ("truck", 265, 40, 46, 44),
 "ford_e150_van": ("van", 225, 26, 34, 46), "dodge_sprinter_2006": ("van", 154, 28, 36, 50),
 "chevrolet_express_2003": ("van", 285, 24, 34, 46), "dodge_grand_caravan_2008": ("van", 197, 38, 38, 66),
 "honda_odyssey_2005": ("van", 255, 42, 40, 70), "toyota_sienna_2004": ("van", 230, 40, 38, 70),
 "ford_freestar_2004": ("van", 201, 36, 36, 64), "chevrolet_uplander_2005": ("van", 200, 34, 34, 64),
 "kia_sedona_2006": ("van", 244, 36, 36, 66),
 # bikes
 "honda_super_cub": ("scooter", 5, 54, 58, -1), "honda_ruckus": ("scooter", 4, 50, 54, -1),
 "vespa_gts250": ("scooter", 22, 58, 66, -1), "honda_rebel_250": ("bike_small", 17, 52, 46, -1),
 "kawasaki_ninja_250r": ("bike_small", 33, 70, 54, -1), "yamaha_dt250": ("bike_small", 21, 62, 48, -1),
 "honda_cr250r": ("bike_small", 46, 74, 52, -1), "suzuki_drz400sm": ("bike_small", 39, 72, 50, -1),
 "honda_xr650l": ("bike_mid", 44, 60, 46, -1), "kawasaki_klr650": ("bike_mid", 42, 56, 44, -1),
 "honda_shadow_vlx": ("bike_mid", 39, 50, 56, -1), "yamaha_vstar_650": ("bike_mid", 40, 48, 58, -1),
 "hd_sportster_883": ("bike_mid", 53, 52, 62, -1), "ducati_monster_696": ("bike_mid", 80, 78, 72, -1),
 "suzuki_sv650": ("bike_mid", 72, 74, 56, -1), "yamaha_fz6": ("bike_mid", 98, 72, 54, -1),
 "triumph_bonneville": ("bike_mid", 46, 56, 76, -1), "norton_commando": ("bike_mid", 58, 60, 78, -1),
 "triumph_thruxton": ("bike_mid", 70, 64, 70, -1), "honda_cb750": ("bike_mid", 67, 56, 70, -1),
 "honda_nighthawk_750": ("bike_mid", 73, 56, 50, -1), "kawasaki_zx6r": ("bike_sport", 123, 86, 66, -1),
 "honda_cbr600rr": ("bike_sport", 118, 88, 66, -1), "suzuki_gsxr750": ("bike_sport", 148, 86, 64, -1),
 "yamaha_r1": ("bike_sport", 172, 88, 70, -1), "suzuki_hayabusa": ("bike_sport", 173, 78, 72, -1),
 "honda_cbr900rr": ("bike_sport", 122, 82, 64, -1), "kawasaki_gpz900r": ("bike_sport", 113, 74, 66, -1),
 "kawasaki_z1": ("bike_big", 82, 58, 74, -1), "kawasaki_kz1000_police": ("bike_big", 90, 58, 56, -1),
 "hd_super_glide": ("bike_big", 61, 46, 70, -1), "hd_fat_boy": ("bike_big", 67, 44, 74, -1),
 "suzuki_m109r": ("bike_big", 123, 50, 70, -1), "hd_softail_springer": ("bike_big", 65, 44, 76, -1),
 "custom_chopper": ("bike_big", 74, 30, 82, -1), "hd_electra_glide": ("bike_big", 68, 40, 68, -1),
 "hd_electra_glide_police": ("bike_big", 70, 42, 60, -1), "bmw_r1200gs": ("bike_big", 100, 64, 56, -1),
 "honda_goldwing": ("bike_big", 117, 44, 64, -1), "bmw_r1200rt": ("bike_big", 110, 58, 58, -1),
 "ural_gear_up": ("bike_big", 41, 30, 62, -1), "hd_tri_glide": ("bike_big", 78, 34, 66, -1),
 # semis
 "mack_b61": ("semi", 205, 14, 70, 20), "autocar_a64": ("semi", 220, 14, 62, 20),
 "ih_emeryville": ("semi", 230, 16, 60, 22), "peterbilt_351": ("semi", 262, 16, 72, 24),
 "mack_f": ("semi", 285, 18, 56, 30), "international_transtar": ("semi", 290, 16, 52, 30),
 "diamond_reo_raider": ("semi", 300, 16, 58, 30), "gmc_astro_95": ("semi", 318, 18, 52, 34),
 "kenworth_w900a": ("semi", 350, 16, 70, 34), "mack_r": ("semi", 335, 16, 58, 28),
 "kenworth_k100": ("semi", 365, 18, 50, 36), "freightliner_coe": ("semi", 340, 18, 48, 34),
 "gmc_general": ("semi", 360, 16, 54, 36), "mack_superliner": ("semi", 400, 16, 64, 40),
 "ford_ltl_9000": ("semi", 380, 18, 54, 40), "ford_f800": ("semi", 210, 22, 42, 28),
 "international_4900": ("semi", 250, 24, 40, 30), "kenworth_t600": ("semi", 425, 22, 50, 48),
 "peterbilt_379": ("semi", 475, 18, 74, 50), "freightliner_century": ("semi", 450, 22, 46, 54),
 "freightliner_classic_xl": ("semi", 500, 18, 66, 52), "western_star_4900": ("semi", 515, 18, 64, 56),
 "international_9900": ("semi", 550, 18, 70, 56), "volvo_vnl_670": ("semi", 485, 24, 50, 64),
 "kenworth_t2000": ("semi", 470, 24, 52, 62),
 # RVs (comfort is their point)
 "vw_westfalia": ("rv", 67, 36, 70, 60), "toyota_sunrader": ("rv", 116, 38, 60, 58),
 "winnebago_lesharo": ("rv", 79, 36, 50, 56), "vixen_21": ("rv", 103, 44, 62, 58),
 "ford_econoline_camper": ("rv", 101, 30, 64, 50), "dodge_travco": ("rv", 202, 22, 66, 64),
 "winnebago_brave": ("rv", 215, 22, 56, 62), "winnebago_minnie_winnie": ("rv", 190, 24, 54, 60),
 "gmc_motorhome": ("rv", 250, 30, 72, 70), "airstream_motorhome": ("rv", 205, 24, 62, 68),
 "roadtrek_190": ("rv", 210, 34, 48, 66), "ford_e350_class_c": ("rv", 255, 26, 46, 72),
 "gas_class_a": ("rv", 305, 20, 48, 80),
 # campers (no engine; comfort and looks)
 "teardrop_1947": ("camper", -1, 50, 72, 36), "spartan_manor": ("camper", -1, 50, 74, 66),
 "shasta_airflyte": ("camper", -1, 50, 76, 50), "serro_scotty": ("camper", -1, 50, 66, 44),
 "airstream_bambi": ("camper", -1, 50, 80, 56), "holiday_house": ("camper", -1, 50, 70, 58),
 "apache_eagle": ("camper", -1, 50, 56, 46), "coleman_popup": ("camper", -1, 50, 44, 42),
 # off-road line-up: ATVs, side-by-sides, go-karts, minibikes, dune buggies
 "honda_rancher_420": ("atv", 25, 52, 48, -1), "honda_recon_250": ("atv", 16, 50, 44, -1),
 "yamaha_grizzly_660": ("atv", 35, 48, 56, -1), "polaris_sportsman_500": ("atv", 32, 50, 50, -1),
 "kawasaki_brute_force_750": ("atv", 46, 46, 60, -1), "yamaha_banshee_350": ("atv", 40, 68, 66, -1),
 "suzuki_ltz400": ("atv", 38, 66, 58, -1), "honda_trx90": ("atv", 7, 44, 46, -1),
 "kawasaki_mule_3010": ("sxs", 20, 34, 40, 40), "polaris_ranger_700": ("sxs", 40, 42, 48, 46),
 "yamaha_rhino_660": ("sxs", 33, 46, 52, 42), "polaris_rzr_800": ("sxs", 50, 60, 64, 40),
 "john_deere_gator_6x4": ("sxs", 18, 30, 42, 38),
 "manco_dingo": ("kart", 6, 56, 44, -1), "carter_talon": ("kart", 9, 58, 48, -1),
 "yerf_dog_spiderbox": ("kart", 13, 60, 56, -1), "sprint_kart_100": ("kart", 20, 82, 62, -1),
 "backyard_fun_kart": ("kart", 5, 50, 40, -1),
 "rupp_roadster_2": ("minibike", 5, 50, 60, -1), "taco_22": ("minibike", 3, 46, 54, -1),
 "baja_doodle_bug": ("minibike", 4, 44, 46, -1), "coleman_ct200u": ("minibike", 6, 48, 44, -1),
 "honda_z50_monkey": ("minibike", 2, 52, 64, -1),
 "meyers_manx": ("buggy", 60, 64, 72, -1), "long_travel_sand_rail": ("buggy", 180, 70, 66, -1),
 "vw_baja_bug": ("buggy", 70, 56, 62, 34), "empi_imp": ("buggy", 54, 62, 64, -1),
 # farm tractors (made-up makes; drawbar-era figures, the puller is built for the county fair)
 "ironwood_1918": ("tractor", 20, 18, 56, -1), "ironwood_1929": ("tractor", 24, 20, 58, -1),
 "prairie_r_1939": ("tractor", 30, 24, 62, -1), "hayfield_twin_1947": ("tractor", 28, 22, 64, -1),
 "granger_utility_1949": ("tractor", 27, 28, 56, -1), "sunrise_wd_1952": ("tractor", 34, 24, 60, -1),
 "prairie_w9_1956": ("tractor", 52, 20, 58, -1), "cornbelt_industrial_1958": ("tractor", 45, 26, 44, -1),
 "hayfield_orchard_1963": ("tractor", 38, 30, 54, -1), "homestead_garden_1965": ("garden", 10, 42, 52, -1),
 "homestead_rider_1968": ("garden", 12, 44, 48, -1), "granger_4000_1972": ("tractor", 55, 28, 50, -1),
 "bigvalley_4440_1978": ("tractor", 130, 26, 58, 52), "bigvalley_8650_1986": ("tractor", 290, 16, 56, 58),
 "granger_1720_1995": ("tractor", 75, 32, 48, -1), "bigvalley_7720_2004": ("tractor", 160, 30, 56, 62),
 "earls_pulling_tractor": ("puller", 620, 28, 72, -1), "mower_racer": ("garden", 22, 52, 60, -1),
 "ironwood_crawler_1946": ("tractor", 42, 16, 52, -1),
 "supermod_puller": ("puller", 1650, 22, 92, -1),
 "aframe_camper": ("camper", -1, 50, 50, 48), "hilo_trailer": ("camper", -1, 50, 46, 52),
 "scamp_13": ("camper", -1, 50, 54, 40), "fleetwood_prowler": ("camper", -1, 50, 42, 60),
 "jayco_jay_flight": ("camper", -1, 50, 46, 70), "airstream_safari": ("camper", -1, 50, 78, 72),
 "forest_river_rpod": ("camper", -1, 50, 58, 54), "offroad_teardrop": ("camper", -1, 50, 64, 38),
 "truck_camper": ("camper", -1, 50, 44, 50), "toy_hauler": ("camper", -1, 50, 48, 62),
 "fifth_wheel": ("camper", -1, 50, 46, 66),
 # holiday cars (ship_holiday.py)
 "coachman_hearse": ("luxury", 325, 40, 66, 60), "parade_convertible": ("luxury", 345, 48, 74, 62),
 "ice_cream_truck": ("van", 145, 30, 58, 40), "wood_panel_wagon": ("family", 195, 40, 58, 66),
 "gold_roadster": ("special", 115, 72, 76, 30),
 "bunny_buggy": ("buggy", 50, 60, 78, -1),
 # 53 ft trailers and the other semi trailers (no engine; handling is how it tows, looks its shine)
 "wabash_dry_van": ("trailer", -1, 52, 44, -1), "utility_reefer": ("trailer", -1, 50, 50, -1),
 "fontaine_flatbed": ("trailer", -1, 56, 48, -1), "transcraft_step_deck": ("trailer", -1, 54, 46, -1),
 "trail_king_lowboy": ("trailer", -1, 44, 52, -1), "heil_fuel_tanker": ("trailer", -1, 46, 64, -1),
 "cottrell_car_hauler": ("trailer", -1, 42, 54, -1), "wilson_livestock": ("trailer", -1, 48, 42, -1),
 "mac_end_dump": ("trailer", -1, 40, 58, -1), "fruehauf_40ft_van": ("trailer", -1, 50, 56, -1),
 "timpte_hopper": ("trailer", -1, 46, 50, -1), "dry_bulk_tanker": ("trailer", -1, 44, 60, -1),
 "pup_trailer": ("trailer", -1, 58, 40, -1),
}

# Classes for vehicles a player makes, and for anything not in the list: the starting points (the Car Editor's
# vehicle settings can set hp; the rest come from here by car.json "class" or the vehicle type).
CLASSES = {
 "economy": [120, 50, 44, 48], "family": [165, 48, 44, 58], "luxury": [230, 46, 60, 68], "sports": [260, 80, 72, 40],
 "muscle": [300, 58, 66, 44], "suv": [220, 38, 46, 56], "truck": [240, 34, 46, 46], "van": [200, 30, 36, 56],
 "race": [600, 94, 70, -1], "special": [150, 60, 60, -1], "scooter": [10, 54, 58, -1], "bike_small": [30, 64, 50, -1],
 "bike_mid": [60, 60, 60, -1], "bike_sport": [130, 84, 66, -1], "bike_big": [80, 46, 68, -1], "semi": [380, 18, 56, 40],
 "rv": [180, 30, 58, 64], "camper": [-1, 50, 58, 54], "trailer": [-1, 48, 50, -1],
 "atv": [30, 50, 50, -1], "sxs": [35, 40, 46, 40], "kart": [10, 58, 48, -1], "minibike": [4, 48, 52, -1], "tractor": [40, 24, 52, -1], "garden": [12, 40, 50, -1], "puller": [600, 30, 70, -1],
 "buggy": [70, 62, 64, -1],
}

def main(out):
    vehicles = {k: {"class": c, "hp": hp, "handling": h, "looks": l, "comfort": co} for k, (c, hp, h, l, co) in sorted(V.items())}
    doc = {"about": "Enhanced performance figures (tools/perf/make_vehicle_perf.py). hp 0 = the built-in factory figure.",
           "classes": {k: dict(zip(["hp", "handling", "looks", "comfort"], v)) for k, v in CLASSES.items()},
           "vehicles": vehicles}
    with open(out, "w") as f:
        json.dump(doc, f, indent=1, sort_keys=False)
        f.write("\n")
    print(f"{len(vehicles)} vehicles -> {out}")

if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "..", "data", "perf", "vehicles.json"))
