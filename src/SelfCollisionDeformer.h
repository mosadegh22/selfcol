#pragma once

#include <maya/MObject.h>
#include <maya/MPxDeformerNode.h>
#include <maya/MString.h>
#include <maya/MTypeId.h>

class SelfCollisionDeformer final : public MPxDeformerNode
{
public:
    enum class CollisionMode : short
    {
        kSelf = 0,
        kExternal = 1,
        kSelfAndExternal = 2
    };

    static void* creator();
    static MStatus initialize();

    MObject getFixedSetupData(
        const MString& name,
        unsigned int geometryIndex) override;

    MStatus deform(
        MDataBlock& dataBlock,
        MItGeometry& geometryIterator,
        const MMatrix& localToWorldMatrix,
        unsigned int geometryIndex) override;

    static const MString kTypeName;
    static const MTypeId kTypeId;

    static MObject aCollisionMode;
    static MObject aColliderMesh;
    static MObject aCollisionRadius;
    static MObject aFalloffRadius;
    static MObject aMaxPush;
    static MObject aAdjacencyDepth;
    static MObject aMaxContacts;
    static MObject aIterations;
    static MObject aStiffness;
};
