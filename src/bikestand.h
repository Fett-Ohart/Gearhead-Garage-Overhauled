// Workshop bike stand (Enhanced): a two-wheeler doesn't lean on its kickstand in the Workshop, it stands on a
// low stand under the engine, built from code like the bay. After the first Chapter 3 act ("The Bike Bay") the
// shop has a proper red paddock stand with a front wheel chock instead of the plain gray one.
#pragma once
#include "model.h"

namespace gh {

// A stand for a bike whose model spans bike_min..bike_max, standing on floor_y. Node names "stand:<thing>".
Model make_bike_stand(Vec3 bike_min, Vec3 bike_max, float floor_y, bool paddock);

// Go-karts (Enhanced) are worked on up on a rolling kart stand, in the same red as the paddock stand: a frame on
// four casters with a top that carries the kart's frame rails kKartStandLift above the floor.
constexpr float kKartStandLift = 34.0f;  // about 53 cm
Model make_kart_stand(Vec3 kart_min, Vec3 kart_max, float floor_y);

// The Workshop car lift (shop growth E1, a Shop Plans step): a two-post lift either side of the car. Built on
// floor_y around a car spanning car_min..car_max. The posts ("lift:posts", "lift:base", "lift:beam") stand on the
// floor; the carriages, arms and pads ("lift:arms") sit under the car's sills, so the game moves them with the car
// (node_xf) while the room drops by up to kLiftRaise. Looks and comfort only: the camera can go under the car.
constexpr float kLiftRaise = 72.0f;  // about 1.1 m
Model make_car_lift(Vec3 car_min, Vec3 car_max, float floor_y, bool racing = false);  // racing: U6 Pit Crew Orange posts

}  // namespace gh
