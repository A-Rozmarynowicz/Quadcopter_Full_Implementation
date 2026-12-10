
#include "Position_Optimizer.hpp"

#include <cmath>

#pragma region Opt_3D

namespace Opt_3D
{
    constexpr int MAX_ITERATIONS = 20;
    constexpr int MAX_DAMPING_TRIALS = 6;

    constexpr float POSITION_TOLERANCE = 1e-4f;
    constexpr float PIVOT_EPSILON = 1e-7f;

    constexpr float INITIAL_LAMBDA = 1e-3f;
    constexpr float MIN_LAMBDA = 1e-7f;
    constexpr float MAX_LAMBDA = 1e7f;

    bool Solve_3x3_3D(float A[3][3], float b[3], float x[3])
    {
        for (int col = 0; col < 3; ++col)
        {
            int pivot = col;
            float max_value = std::fabs(A[col][col]);

            for (int row = col + 1; row < 3; ++row)
            {
                float value = std::fabs(A[row][col]);

                if (value > max_value)
                {
                    max_value = value;
                    pivot = row;
                }
            }

            if (!std::isfinite(max_value) ||
                max_value < PIVOT_EPSILON)
                return false;

            if (pivot != col)
            {
                for (int j = 0; j < 3; ++j)
                {
                    float temp = A[col][j];
                    A[col][j] = A[pivot][j];
                    A[pivot][j] = temp;
                }

                float temp = b[col];
                b[col] = b[pivot];
                b[pivot] = temp;
            }

            for (int row = col + 1; row < 3; ++row)
            {
                float factor = A[row][col] / A[col][col];

                for (int j = col; j < 3; ++j)
                    A[row][j] -= factor * A[col][j];

                b[row] -= factor * b[col];
            }
        }

        for (int row = 2; row >= 0; --row)
        {
            float sum = b[row];

            for (int j = row + 1; j < 3; ++j)
                sum -= A[row][j] * x[j];

            if (!std::isfinite(A[row][row]) ||
                std::fabs(A[row][row]) < PIVOT_EPSILON)
                return false;

            x[row] = sum / A[row][row];

            if (!std::isfinite(x[row]))
                return false;
        }

        return true;
    }

    bool Compute_Cost_3D(
        const UWB_Measurement (&measurements)[NUMBER_OF_LIGHTHOUSES],
        Position (&LGHS_positions)[NUMBER_OF_LIGHTHOUSES],
        float (&weights)[NUMBER_OF_LIGHTHOUSES],
        const Position& p,
        float& cost)
    {
        cost = 0.0f;

        for (int i = 0; i < NUMBER_OF_LIGHTHOUSES; ++i)
        {
            const auto& m = measurements[i];
            const Position& l = LGHS_positions[m.lgh_index];

            float dx = p.x - l.x;
            float dy = p.y - l.y;
            float dz = p.z - l.z;

            float predicted = std::sqrt(
                dx * dx + dy * dy + dz * dz);

            float residual = predicted - m.range;

            cost += weights[i] * residual * residual;
        }

        return std::isfinite(cost);
    }
}

bool Levenberg_Marquardt_3D(
    UWB_Measurement (&measurements)[NUMBER_OF_LIGHTHOUSES],
    Position (&LGHS_positions)[NUMBER_OF_LIGHTHOUSES],
    float (&weights)[NUMBER_OF_LIGHTHOUSES],
    Position& starting_point,
    Position& estimated_position)
{
    Position p = starting_point;
    estimated_position = p;

    if (!std::isfinite(p.x) ||
        !std::isfinite(p.y) ||
        !std::isfinite(p.z))
        return false;

    for (int i = 0; i < NUMBER_OF_LIGHTHOUSES; ++i)
    {
        const auto& m = measurements[i];

        if (m.lgh_index >= NUMBER_OF_LIGHTHOUSES ||
            !std::isfinite(m.range) ||
            m.range < 0.0f ||
            !std::isfinite(weights[i]) ||
            weights[i] < 0.0f)
            return false;

        const Position& l = LGHS_positions[m.lgh_index];

        if (!std::isfinite(l.x) ||
            !std::isfinite(l.y) ||
            !std::isfinite(l.z))
            return false;
    }

    float cost;

    if (!Opt_3D::Compute_Cost_3D(
        measurements, LGHS_positions, weights, p, cost))
        return false;

    float lambda = Opt_3D::INITIAL_LAMBDA;

    for (int iteration = 0;
         iteration < Opt_3D::MAX_ITERATIONS;
         ++iteration)
    {
        float H[3][3] = {};
        float g[3] = {};

        for (int i = 0; i < NUMBER_OF_LIGHTHOUSES; ++i)
        {
            const auto& m = measurements[i];
            const Position& l = LGHS_positions[m.lgh_index];

            float dx = p.x - l.x;
            float dy = p.y - l.y;
            float dz = p.z - l.z;

            float predicted = std::sqrt(
                dx * dx + dy * dy + dz * dz);

            if (!std::isfinite(predicted) || predicted < 1e-6f)
                return false;

            float residual = predicted - m.range;

            float J[3] = {
                dx / predicted,
                dy / predicted,
                dz / predicted
            };

            float w = weights[i];

            for (int row = 0; row < 3; ++row)
            {
                g[row] += w * J[row] * residual;

                for (int col = 0; col < 3; ++col)
                    H[row][col] += w * J[row] * J[col];
            }
        }

        float gradient_squared =
            g[0] * g[0] +
            g[1] * g[1] +
            g[2] * g[2];

        if (!std::isfinite(gradient_squared))
            return false;

        if (gradient_squared < 1e-12f)
            return true;

        bool accepted = false;

        for (int trial = 0;
             trial < Opt_3D::MAX_DAMPING_TRIALS;
             ++trial)
        {
            float A[3][3];
            float rhs[3] = { -g[0], -g[1], -g[2] };
            float delta[3] = {};

            for (int row = 0; row < 3; ++row)
            {
                for (int col = 0; col < 3; ++col)
                    A[row][col] = H[row][col];

                float scale = H[row][row];

                if (scale < 1e-6f)
                    scale = 1e-6f;

                A[row][row] += lambda * scale;
            }

            if (!Opt_3D::Solve_3x3_3D(A, rhs, delta))
            {
                lambda *= 10.0f;

                if (lambda > Opt_3D::MAX_LAMBDA)
                    return false;

                continue;
            }

            float delta_squared =
                delta[0] * delta[0] +
                delta[1] * delta[1] +
                delta[2] * delta[2];

            if (delta_squared <
                Opt_3D::POSITION_TOLERANCE *
                Opt_3D::POSITION_TOLERANCE)
                return true;

            Position candidate = {
                p.x + delta[0],
                p.y + delta[1],
                p.z + delta[2]
            };

            float candidate_cost;

            if (std::isfinite(candidate.x) &&
                std::isfinite(candidate.y) &&
                std::isfinite(candidate.z) &&
                Opt_3D::Compute_Cost_3D(
                    measurements,
                    LGHS_positions,
                    weights,
                    candidate,
                    candidate_cost) &&
                candidate_cost < cost)
            {
                p = candidate;
                cost = candidate_cost;
                estimated_position = p;

                lambda *= 0.3f;

                if (lambda < Opt_3D::MIN_LAMBDA)
                    lambda = Opt_3D::MIN_LAMBDA;

                accepted = true;
                break;
            }

            lambda *= 10.0f;

            if (lambda > Opt_3D::MAX_LAMBDA)
                break;
        }

        if (!accepted)
            return false;
    }

    return true;
}

#pragma endregion


// ---------------------------------------------------------------------------
// 2D OPTIMIZER
// ---------------------------------------------------------------------------

#pragma region Opt_2D

namespace Opt_2D
{
    constexpr int MAX_ITERATIONS = 20;
    constexpr int MAX_DAMPING_TRIALS = 6;

    constexpr float POSITION_TOLERANCE = 1e-4f;
    constexpr float PIVOT_EPSILON = 1e-7f;

    constexpr float INITIAL_LAMBDA = 1e-3f;
    constexpr float MIN_LAMBDA = 1e-7f;
    constexpr float MAX_LAMBDA = 1e7f;


    bool Solve_2x2_2D(float A[2][2], float b[2], float x[2])
    {
        if (std::fabs(A[1][0]) > std::fabs(A[0][0]))
        {
            for (int j = 0; j < 2; ++j)
            {
                float temp = A[0][j];
                A[0][j] = A[1][j];
                A[1][j] = temp;
            }

            float temp = b[0];
            b[0] = b[1];
            b[1] = temp;
        }

        if (!std::isfinite(A[0][0]) ||
            std::fabs(A[0][0]) < PIVOT_EPSILON)
            return false;

        float factor = A[1][0] / A[0][0];

        A[1][1] -= factor * A[0][1];
        b[1] -= factor * b[0];

        if (!std::isfinite(A[1][1]) ||
            std::fabs(A[1][1]) < PIVOT_EPSILON)
            return false;

        x[1] = b[1] / A[1][1];
        x[0] = (b[0] - A[0][1] * x[1]) / A[0][0];

        return std::isfinite(x[0]) &&
               std::isfinite(x[1]);
    }


    bool Compute_Cost_2D(
        const UWB_Measurement (&measurements)[NUMBER_OF_LIGHTHOUSES],
        Position (&LGHS_positions)[NUMBER_OF_LIGHTHOUSES],
        float (&weights)[NUMBER_OF_LIGHTHOUSES],
        const Position& p,
        float& cost)
    {
        cost = 0.0f;

        for (int i = 0; i < NUMBER_OF_LIGHTHOUSES; ++i)
        {
            const auto& m = measurements[i];
            const Position& l = LGHS_positions[m.lgh_index];

            float dx = p.x - l.x;
            float dy = p.y - l.y;
            float dz = p.z - l.z;

            // Full 3D distance with fixed object height.
            float predicted = std::sqrt(
                dx * dx + dy * dy + dz * dz);

            float residual = predicted - m.range;

            cost += weights[i] * residual * residual;
        }

        return std::isfinite(cost);
    }
}


bool Levenberg_Marquardt_2D(
    UWB_Measurement (&measurements)[NUMBER_OF_LIGHTHOUSES],
    Position (&LGHS_positions)[NUMBER_OF_LIGHTHOUSES],
    float (&weights)[NUMBER_OF_LIGHTHOUSES],
    Position& starting_point,
    Position& estimated_position)
{
    Position p = starting_point;
    estimated_position = p;

    // Fixed height must also be finite.
    if (!std::isfinite(p.x) ||
        !std::isfinite(p.y) ||
        !std::isfinite(p.z))
        return false;

    // Validate measurements and lighthouse positions.
    for (int i = 0; i < NUMBER_OF_LIGHTHOUSES; ++i)
    {
        const auto& m = measurements[i];

        if (m.lgh_index >= NUMBER_OF_LIGHTHOUSES ||
            !std::isfinite(m.range) ||
            m.range < 0.0f ||
            !std::isfinite(weights[i]) ||
            weights[i] < 0.0f)
            return false;

        const Position& l = LGHS_positions[m.lgh_index];

        if (!std::isfinite(l.x) ||
            !std::isfinite(l.y) ||
            !std::isfinite(l.z))
            return false;
    }

    float cost;

    if (!Opt_2D::Compute_Cost_2D(
        measurements,
        LGHS_positions,
        weights,
        p,
        cost))
        return false;

    float lambda = Opt_2D::INITIAL_LAMBDA;

    for (int iteration = 0;
         iteration < Opt_2D::MAX_ITERATIONS;
         ++iteration)
    {
        float H[2][2] = {};
        float g[2] = {};

        // Build weighted normal equations.
        for (int i = 0; i < NUMBER_OF_LIGHTHOUSES; ++i)
        {
            const auto& m = measurements[i];
            const Position& l = LGHS_positions[m.lgh_index];

            float dx = p.x - l.x;
            float dy = p.y - l.y;
            float dz = p.z - l.z;

            // Full 3D predicted distance.
            float predicted = std::sqrt(
                dx * dx + dy * dy + dz * dz);

            if (!std::isfinite(predicted) || predicted < 1e-6f)
                return false;

            float residual = predicted - m.range;

            // Jacobian only with respect to X and Y.
            // Z remains fixed.
            float J[2] = {
                dx / predicted,
                dy / predicted
            };

            float w = weights[i];

            for (int row = 0; row < 2; ++row)
            {
                g[row] += w * J[row] * residual;

                for (int col = 0; col < 2; ++col)
                    H[row][col] += w * J[row] * J[col];
            }
        }

        float gradient_squared =
            g[0] * g[0] +
            g[1] * g[1];

        if (!std::isfinite(gradient_squared))
            return false;

        if (gradient_squared < 1e-12f)
            return true;

        bool accepted = false;

        for (int trial = 0;
             trial < Opt_2D::MAX_DAMPING_TRIALS;
             ++trial)
        {
            float A[2][2];
            float rhs[2] = { -g[0], -g[1] };
            float delta[2] = {};

            for (int row = 0; row < 2; ++row)
            {
                for (int col = 0; col < 2; ++col)
                    A[row][col] = H[row][col];

                float scale = H[row][row];

                if (scale < 1e-6f)
                    scale = 1e-6f;

                A[row][row] += lambda * scale;
            }

            if (!Opt_2D::Solve_2x2_2D(A, rhs, delta))
            {
                lambda *= 10.0f;

                if (lambda > Opt_2D::MAX_LAMBDA)
                    return false;

                continue;
            }

            float delta_squared =
                delta[0] * delta[0] +
                delta[1] * delta[1];

            if (delta_squared <
                Opt_2D::POSITION_TOLERANCE *
                Opt_2D::POSITION_TOLERANCE)
                return true;

            // Update X and Y only.
            // Z remains at the known fixed height.
            Position candidate = {
                p.x + delta[0],
                p.y + delta[1],
                p.z
            };

            float candidate_cost;

            if (std::isfinite(candidate.x) &&
                std::isfinite(candidate.y) &&
                Opt_2D::Compute_Cost_2D(
                    measurements,
                    LGHS_positions,
                    weights,
                    candidate,
                    candidate_cost) &&
                candidate_cost < cost)
            {
                p = candidate;
                cost = candidate_cost;
                estimated_position = p;

                lambda *= 0.3f;

                if (lambda < Opt_2D::MIN_LAMBDA)
                    lambda = Opt_2D::MIN_LAMBDA;

                accepted = true;
                break;
            }

            lambda *= 10.0f;

            if (lambda > Opt_2D::MAX_LAMBDA)
                break;
        }

        if (!accepted)
            return false;
    }

    return true;
}


#pragma endregion


// ---------------------------------------------------------------------------
// MAIN POSITION OPTIMIZER
// ---------------------------------------------------------------------------

bool Optimize_Position(
    UWB_Measurement (&measurements)[NUMBER_OF_LIGHTHOUSES],
    Position (&LGHS_positions)[NUMBER_OF_LIGHTHOUSES],
    float (&weights)[NUMBER_OF_LIGHTHOUSES],
    Position& starting_point,
    Position& estimated_position)
{
#ifdef SETUP_2D
    return Levenberg_Marquardt_2D(
        measurements,
        LGHS_positions,
        weights,
        starting_point,
        estimated_position);

#else

    return Levenberg_Marquardt_3D(
        measurements,
        LGHS_positions,
        weights,
        starting_point,
        estimated_position);

#endif
}
