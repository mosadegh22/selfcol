#include "solver/SelfCollisionSolver.h"

#include <algorithm>

namespace selfcol::solver {

void SelfCollisionSolver::solve(
    MPointArray& points,
    const std::vector<collision::VertexContact>& contacts,
    const SolverSettings& settings) const
{
    const double stiffness = std::clamp(settings.stiffness, 0.0, 1.0);
    const int iterations = std::max(settings.iterations, 1);

    // Minimal deterministic projection kernel. Contact generation is added in Phase 02.
    for (int iteration = 0; iteration < iterations; ++iteration) {
        for (const collision::VertexContact& contact : contacts) {
            if (contact.vertexIndex >= points.length() || contact.penetrationDepth <= 0.0) {
                continue;
            }
            points[contact.vertexIndex] +=
                contact.normal * (contact.penetrationDepth * stiffness / iterations);
        }
    }
}

} // namespace selfcol::solver
