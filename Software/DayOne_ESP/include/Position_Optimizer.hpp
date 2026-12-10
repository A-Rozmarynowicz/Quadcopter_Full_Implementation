
#ifndef POSITION_OPTIMIZER_HPP
#define POSITION_OPTIMIZER_HPP

#include "Configuration.hpp"
#include "UWB.hpp"

bool Levenberg_Marquardt_3D(
    UWB_Measurement (&measurements)[NUMBER_OF_LIGHTHOUSES],
    Position (&LGHS_positions)[NUMBER_OF_LIGHTHOUSES],
    float (&weights)[NUMBER_OF_LIGHTHOUSES],
    Position& starting_point,
    Position& estimated_position);

bool Levenberg_Marquardt_2D(
    UWB_Measurement (&measurements)[NUMBER_OF_LIGHTHOUSES],
    Position (&LGHS_positions)[NUMBER_OF_LIGHTHOUSES],
    float (&weights)[NUMBER_OF_LIGHTHOUSES],
    Position& starting_point,
    Position& estimated_position);


bool Optimize_Position(
    UWB_Measurement (&measurements)[NUMBER_OF_LIGHTHOUSES],
    Position (&LGHS_positions)[NUMBER_OF_LIGHTHOUSES],
    float (&weights)[NUMBER_OF_LIGHTHOUSES],
    Position& starting_point,
    Position& estimated_position);


#endif
