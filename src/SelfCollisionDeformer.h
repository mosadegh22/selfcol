#pragma once

#include <maya/MObject.h>
#include <maya/MPxDeformerNode.h>
#include <maya/MString.h>
#include <maya/MTypeId.h>

class SelfCollisionDeformer final : public MPxDeformerNode
{
public:
    static void* creator();
    static MStatus initialize();

    MStatus deform(
        MDataBlock& dataBlock,
        MItGeometry& geometryIterator,
        const MMatrix& localToWorldMatrix,
        unsigned int geometryIndex) override;

    static const MString kTypeName;
    static const MTypeId kTypeId;

    static MObject aCollisionRadius;
    static MObject aIterations;
    static MObject aStiffness;
};
