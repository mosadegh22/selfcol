#pragma once

#include <cstdint>

#include <maya/MPoint.h>
#include <maya/MVector.h>

namespace selfcol::collision {

struct VertexContact
{
    std::uint32_t vertexIndex = 0;
    std::uint32_t triangleIndex = 0;
    MPoint closestPoint;
    MVector normal;
    double penetrationDepth = 0.0;
};

} // namespace selfcol::collision
