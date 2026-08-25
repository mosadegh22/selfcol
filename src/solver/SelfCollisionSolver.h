#pragma once

#include <vector>

#include <maya/MPointArray.h>

#include "collision/CollisionTypes.h"

namespace selfcol::solver {

struct SolverSettings
{
    double collisionRadius = 0.1;
    double stiffness = 1.0;
    int iterations = 4;
};

class SelfCollisionSolver
{
public:
    void solve(
        MPointArray& points,
        const std::vector<collision::VertexContact>& contacts,
        const SolverSettings& settings) const;
};

} // namespace selfcol::solver
