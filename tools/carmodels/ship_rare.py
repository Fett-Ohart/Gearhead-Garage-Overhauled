"""Builds the rare vehicles' cars (rare_cars.py, shop growth Phase 7 V1-V30) into an asset pack the way ship_cars.py
ships the 2002-2010 cars (MAKE CAR, check_car, kit), with their own save ids (420-449), set "rare", unlock "secret"
(never a random job, auction lot or yard find: story events and one-off characters bring them, see career.cpp) and
their factory colors. Enhanced only. Run: python3 -I ship_rare.py <assets out> <gh_remodel> [folder ...]"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import ship_cars  # noqa: E402

# save ids never change once shipped (saves refer to them)
IDS = {"ford_model_t_1915": 420, "ford_model_a_1930": 421, "ford_model_aa_1930": 422, "tucker_48_1948": 423,
       "bmw_isetta_1955": 424, "delorean_dmc12_1981": 425, "dodge_power_wagon_1946": 426, "moonshiner_coupe_1940": 427,
       "cord_810_1936": 428, "duesenberg_j_1930": 429, "chrysler_airflow_1934": 430, "auburn_boattail_1935": 431,
       "davis_divan_1948": 432, "crosley_hotshot_1949": 433, "messerschmitt_kr200": 434, "amphicar_770_1961": 435,
       "chrysler_turbine_1963": 436, "studebaker_avanti_1963": 437, "plymouth_superbird_1970": 438,
       "bricklin_sv1_1974": 439, "divco_milk_truck_1955": 440, "willys_mb_1943": 441, "land_rover_series1_1950": 442,
       "dream_car_1950s": 443}
# factory colors (paint chart indexes): Black 0, Royal Blue 2, Rust Brown 3, Forest Green 15, Yellow 24, Cream 25, White 26
FACTORY = {"ford_model_t_1915": [0], "ford_model_a_1930": [25, 15, 2, 3, 0], "ford_model_aa_1930": [15, 0, 3],
           "dodge_power_wagon_1946": [15, 0],
           "moonshiner_coupe_1940": [0, 15, 3],
           "willys_mb_1943": [12], "land_rover_series1_1950": [19, 13],
           "divco_milk_truck_1955": [26, 25],
           "bmw_isetta_1955": [23, 10, 25, 2],
           "delorean_dmc12_1981": [13],
           "tucker_48_1948": [3, 2, 15, 0, 26],
           "studebaker_avanti_1963": [26, 0, 3, 24], "bricklin_sv1_1974": [9, 21, 6, 26],
           "plymouth_superbird_1970": [9, 24, 17, 18, 26], "chrysler_turbine_1963": [3],
           "chrysler_airflow_1934": [0, 16, 13, 3], "cord_810_1936": [0, 25, 3, 15, 13],
           "crosley_hotshot_1949": [24, 3, 26, 2], "amphicar_770_1961": [26, 7, 2, 23, 3],
           "duesenberg_j_1930": [0, 1, 3, 25, 16], "auburn_boattail_1935": [25, 3, 0, 26, 24],
           "davis_divan_1948": [13, 26, 3], "messerschmitt_kr200": [3, 2, 26, 23, 0],
           "dream_car_1950s": [20, 26, 9, 14]}
# standard-list items an old car can't sensibly have (kitcheck "kit_skip")
OPEN = {"Glass": "an open car: no side or back glass to tint"}
SKIP = {"ford_model_t_1915": {"Aero": "a 1915 tourer takes no wing", **OPEN},
        "ford_model_a_1930": {"Aero": "a 1930 roadster takes no wing", **OPEN},
        "ford_model_aa_1930": {"Aero": "a 1930 farm truck takes no wing"},
        "dodge_power_wagon_1946": {"Aero": "a 1946 work truck takes no wing"},
        "moonshiner_coupe_1940": {"Aero": "a 1940 coupe takes no wing"},
        "willys_mb_1943": {"Aero": "a wartime jeep takes no wing", "Doors": "a wartime jeep has no doors", **OPEN},
        "land_rover_series1_1950": {"Aero": "a 1950 farm runabout takes no wing",
                                    "Glass": "canvas side screens: no side or back glass to tint"},
        "divco_milk_truck_1955": {"Aero": "a 1955 milk truck takes no wing"},
        "bmw_isetta_1955": {"Aero": "a bubble car takes no wing",
                            "Doors": "the whole front is the door (the Front End part)"},
        "delorean_dmc12_1981": {},
        "tucker_48_1948": {"Aero": "a 1948 sedan takes no wing"},
        "studebaker_avanti_1963": {"Aero": "a 1963 coupe takes no wing"},
        "plymouth_superbird_1970": {"Aero": "the big wing and nose cone come stock"},
        "chrysler_turbine_1963": {"Aero": "a 1963 hardtop takes no wing"},
        "chrysler_airflow_1934": {"Aero": "a 1934 sedan takes no wing"},
        "cord_810_1936": {"Aero": "a 1936 sedan takes no wing"},
        "crosley_hotshot_1949": {"Aero": "a 1949 roadster takes no wing", "Doors": "no doors", **OPEN},
        "amphicar_770_1961": {"Aero": "a boat takes no wing", **OPEN},
        "duesenberg_j_1930": {"Aero": "a 1930 phaeton takes no wing", **OPEN},
        "auburn_boattail_1935": {"Aero": "a 1935 speedster takes no wing", **OPEN},
        "davis_divan_1948": {"Aero": "a 1948 three-wheeler takes no wing"},
        "messerschmitt_kr200": {"Aero": "a bubble car takes no wing", "Doors": "the bubble canopy is the door"},
        "dream_car_1950s": {"Aero": "a show car with its own fins takes no wing"}}


def main(out, gh_remodel, only=()):
    ship_cars.MODULES = ["rare_cars"]
    ship_cars.SET = "rare"
    ship_cars.FIRST_ID, ship_cars.LAST_ID = 420, 449
    import rare_cars
    ship_cars.IDS = {f: i for f, i in IDS.items() if f in dict(rare_cars.CARS)}
    saved = (ship_cars.MODULES, ship_cars.SET, ship_cars.FIRST_ID, ship_cars.LAST_ID, ship_cars.IDS)
    try:
        ship_cars.main(out, gh_remodel, only)
    finally:
        ship_cars.MODULES, ship_cars.SET, ship_cars.FIRST_ID, ship_cars.LAST_ID, ship_cars.IDS = saved
    index_path = os.path.join(out, "cars", "index.json")
    index = json.load(open(index_path))
    for row in index:
        if row.get("folder") in IDS and 420 <= row.get("id", -1) <= 449:
            row["unlock"] = "secret"
            cj_path = os.path.join(out, "cars", row["folder"], "car.json")
            cj = json.load(open(cj_path))
            cj["unlock"] = "secret"
            cj["factory_colors"] = FACTORY.get(row["folder"], [])
            if row["folder"] in SKIP:
                cj["kit_skip"] = {**cj.get("kit_skip", {}), **SKIP[row["folder"]]}
            json.dump(cj, open(cj_path, "w"), indent=1)
    json.dump(index, open(index_path, "w"), indent=1)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], set(sys.argv[3:]))
