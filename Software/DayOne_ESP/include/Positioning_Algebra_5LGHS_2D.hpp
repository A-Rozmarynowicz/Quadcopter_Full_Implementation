
#ifndef POSITIONING_ALGEBRA_5LGHS_2D_HPP
#define POSITIONING_ALGEBRA_5LGHS_2D_HPP

#include "Configuration.hpp"
#include "UWB.hpp"

namespace ALGEBRA_5LGHS_2D {

extern float B_vector_constants[5];
extern float A_matrix[4][2];
extern float AT_matrix[2][4];
extern float ATA_matrix[2][2];
extern float ATA_inv_matrix[2][2];
extern float B_vector[4];
extern float ATB_vector[2];

bool Build_Constant_Matrices(Position (&lghs_positions)[5]);

void Estimate_Position(
    const UWB_Measurement (&distances_to_lghs)[5],
    Position &position
);

void _build_a_matrix(Position (&lghs_positions)[5]);
void _build_at_matrix();
void _build_ata_matrix();
uint8_t _build_ata_inv_matrix();
void _build_b_vector_constants(Position (&lghs_positions)[5]);
void _build_b_vector(const UWB_Measurement (&distances_to_lghs)[5]);
void _calculate_atb_vector();
void _calculate_solution(Position &position);

}

#endif
