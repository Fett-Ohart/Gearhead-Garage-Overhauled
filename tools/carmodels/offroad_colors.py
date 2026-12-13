"""Factory colours (paint chart numbers, 0-26) per off-road vehicle: car.json "colors". A job or reward vehicle
arrives in one of them 3 times in 4 (Enhanced), otherwise any chart colour.
Chart: 0 black, 1 navy, 2 blue, 3 maroon, 6 red, 9 orange, 12 olive, 13 grey, 15 dark green, 16 teal, 17 steel blue,
18 green, 21 lime, 24 yellow, 25 cream, 26 white."""
COLORS = {
    # quads
    "honda_rancher_420": [6, 12, 15], "honda_recon_250": [6, 12, 2], "yamaha_grizzly_660": [15, 2, 13],
    "polaris_sportsman_500": [6, 1, 12], "kawasaki_brute_force_750": [21, 0, 3], "yamaha_banshee_350": [2, 26, 6],
    "suzuki_ltz400": [24, 1, 26], "honda_trx90": [6, 26],
    # side-by-sides
    "kawasaki_mule_3010": [21, 12, 13], "polaris_ranger_700": [6, 12, 13], "yamaha_rhino_660": [2, 15, 25],
    "polaris_rzr_800": [26, 6, 0], "john_deere_gator_6x4": [15],
    # karts
    "manco_dingo": [6, 1], "carter_talon": [24, 0], "yerf_dog_spiderbox": [9, 2], "sprint_kart_100": [17, 6, 26],
    "backyard_fun_kart": [6, 2, 24],
    # minibikes
    "rupp_roadster_2": [9, 6], "taco_22": [6, 24], "baja_doodle_bug": [6, 2], "coleman_ct200u": [6, 0],
    "honda_z50_monkey": [6, 24, 2],
    # buggies
    "meyers_manx": [9, 24, 17, 21], "long_travel_sand_rail": [0, 6, 13], "vw_baja_bug": [24, 2, 9, 26],
    "empi_imp": [21, 9, 6],
}
