"""Builds the holiday vehicles (cars_holiday.py) into an asset pack, the same way ship_cars.py ships the 2002-2010 cars
(MAKE CAR, check_car, kit), with their own save ids (400-419), set "holiday" and the months they come in: a holiday
vehicle only turns up as a random job or at the auction in its season (car.json / cars/index.json "months").
Enhanced only (the set keeps them out of Original). Run: python3 -I ship_holiday.py <assets out> <gh_remodel> [folder ...]"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import ship_cars  # noqa: E402

IDS = {"coachman_hearse": 400, "parade_convertible": 401, "ice_cream_truck": 402, "wood_panel_wagon": 403,
       "gold_roadster": 404}
MONTHS = {"coachman_hearse": [10],                # Halloween: October
          "parade_convertible": [6, 7],              # July 4
          "ice_cream_truck": [5, 6, 7, 8],           # summer
          "wood_panel_wagon": [10, 11],              # Thanksgiving
          "gold_roadster": [3]}                      # St. Patrick's
# factory colors (paint chart indexes): Black 0, Royal Blue 2, Rust Brown 3, Forest Green 15, Yellow 24, Cream 25, White 26
FACTORY = {"coachman_hearse": [0, 26, 4], "parade_convertible": [0, 26, 2], "ice_cream_truck": [26, 25],
           "wood_panel_wagon": [25, 3, 12], "gold_roadster": [24, 15]}
# standard items a holiday vehicle can't sensibly have (tools/kitcheck.py, car.json "kit_skip")
KIT_SKIP = {"parade_convertible": {"Glass": "an open parade convertible: only a windshield, no windows to tint"},
            "gold_roadster": {"Glass": "an open roadster: only a low windshield, no windows to tint"}}


def main(out, gh_remodel, only=()):
    ship_cars.MODULES = ["cars_holiday"]
    ship_cars.SET = "holiday"
    ship_cars.FIRST_ID, ship_cars.LAST_ID = 400, 419
    ship_cars.IDS = IDS
    ship_cars.main(out, gh_remodel, only)
    index_path = os.path.join(out, "cars", "index.json")
    index = json.load(open(index_path))
    for row in index:
        months = MONTHS.get(row.get("folder"))
        if months and 400 <= row.get("id", -1) <= 419:
            row["months"] = months
            cj_path = os.path.join(out, "cars", row["folder"], "car.json")
            cj = json.load(open(cj_path))
            cj["months"] = months
            cj["factory_colors"] = FACTORY.get(row["folder"], [])
            if row["folder"] in KIT_SKIP:
                cj["kit_skip"] = KIT_SKIP[row["folder"]]
            json.dump(cj, open(cj_path, "w"), indent=1)
    json.dump(index, open(index_path, "w"), indent=1)
    if not only:   # the rare vehicles' cars ride along in this step (no new pack step: tools/sharedpack.py vehicle_cmds)
        import ship_rare
        ship_rare.main(out, gh_remodel)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], set(sys.argv[3:]))
