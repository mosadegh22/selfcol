#pragma once

#include <maya/MObject.h>
#include <maya/MStatus.h>
#include <maya/MString.h>

namespace selfcol::topology {

class MeshTopology
{
public:
    static const MString kBufferName;

    // Packed int array layout:
    // [magic, version, vertexCount, triangleCount, triangleIndexCount,
    //  exclusionOffsetCount, exclusionIndexCount, triangleIndices...,
    //  exclusionOffsets..., exclusionTriangleIndices...]
    static MObject buildPackedData(
        const MObject& meshData,
        unsigned int adjacencyDepth,
        MStatus* returnStatus = nullptr);

private:
    MeshTopology() = delete;
};

} // namespace selfcol::topology
