# Vehicle types (Enhanced)

One file per type. build_assets.py copies them to the pack's `kinds/` folder with an `index.json`; the game reads
them at start (src/kinds.cpp). `car` and `bike` are also built into the game with these same values, so a pack
without this folder plays the same. A car.json `"kind"` names a type; one the game doesn't know reads as a car.

| Field | Meaning |
| --- | --- |
| id | the name car.json and model files use (letters, digits, _) |
| label, noun | shown in lists; customers' words ("the whole bike") |
| base | `car` or `bike`: the built-in behavior it borrows (bike stand, frame tints, bike badges, bike ready parts) |
| lean | radians a parked one leans (bikes: kickstand); 0 stands level |
| labor | multiplier on the labor part of a job's fee, by skill level 0-4 (1 = normal: labor already pays for every part and bolt) |
| share | part of random jobs and auctions when any are installed (cars get what is left) |
| id_first, id_last | ids shipped vehicles of this type use (player-made ones are 1000+) |
| parts, bolts | a typical one, for MAKE CAR's job-length report |
| tires | tire and wheel family: wheel parts fit only types of the same family |
| prices | `car` or `bike`: which price and bolt suggestions new parts get |
| size | small, normal, large, xlarge: camera distance, lot spacing, workshop bay |
| length | a typical one's length in game units (64 to the meter): blueprints and the size ghost |
| engines | engine sound types offered in the Model Creator (empty: all) |
| starter | a model file in this folder that New starts from (empty: the built-in car or bike) |
| decal_spots | words a mesh name must hold for decals to go on it, any case (empty: anywhere); a made vehicle's own marked pieces (car.json `decal_spots`) win |
| engine | false: no engine (a trailer): the Model Creator's check doesn't ask for an engine block or starter |
| hitch | true: one must have a hitch marked (a trailer's coupler), and the check says so |
| interior | true: pieces marked Inside show on the Workshop's INTERIOR tab (car.json "interior"): campers and RVs (living area), cars and semis (dash, seats, carpet, trim) |
| sets | shipped sets inside the type: `{"id", "share", "id_first", "id_last"}`. Vehicles whose cars/index.json row has that `"set"` take `share` of this type's random jobs, auctions and reward cars when installed; vehicles in no set get the rest |

`car` has one set, `2000s`: the 79 shipped 2002-2010 cars (81 with the Crown Victoria's Sedan / Police / Taxi trims, ids
200-299, tools/carmodels/ship_cars.py) take 0.6 of the car picks, the original cars (and the player's own) 0.4. Next to
bikes (0.25 of all) that is 45% 2000s cars, 30% other cars, 25% bikes. Sets are Enhanced only: Original never offers them.

`trailer` (share 0: no random jobs or auctions until its own vehicles ship) starts from a built-in flatbed with a
coupler marked as its hitch.

`rig` (semi tractors, ids 750-799, xlarge, truck tires), `camper` (ids 800-849, no engine, hitch, interior: the Workshop tests the lights in
Start Engine's place) and `rv` (motorhomes, ids 850-899, large, interior) are the Big Rigs and Road Trip types; share 0 until their vehicles ship.

`tractor` (farm tractors, ids 950-999, normal size, its own "tractor" tire family so tractor wheels never fit cars) has
starters Row-crop, Utility, Garden and Puller (tools/carmodels/tractor_starters.py) and a standard parts list for the kit
checker. Share 0 until its tractors ship.
