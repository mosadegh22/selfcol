#include "SelfCollisionDeformer.h"
#include "topology/MeshTopology.h"

#include <maya/MDataBlock.h>
#include <maya/MDataHandle.h>
#include <maya/MFnEnumAttribute.h>
#include <maya/MFnNumericAttribute.h>
#include <maya/MFnTypedAttribute.h>
#include <maya/MItGeometry.h>
#include <maya/MMatrix.h>
#include <maya/MPlug.h>

const MString SelfCollisionDeformer::kTypeName("selfCollisionDeformer");

// Development-only ID. Obtain a unique Autodesk ID before public distribution.
const MTypeId SelfCollisionDeformer::kTypeId(0x0013B1C0);

MObject SelfCollisionDeformer::aCollisionMode;
MObject SelfCollisionDeformer::aColliderMesh;
MObject SelfCollisionDeformer::aCollisionRadius;
MObject SelfCollisionDeformer::aFalloffRadius;
MObject SelfCollisionDeformer::aMaxPush;
MObject SelfCollisionDeformer::aAdjacencyDepth;
MObject SelfCollisionDeformer::aMaxContacts;
MObject SelfCollisionDeformer::aIterations;
MObject SelfCollisionDeformer::aStiffness;


void* SelfCollisionDeformer::creator()
{
    return new SelfCollisionDeformer();
}

MStatus SelfCollisionDeformer::initialize()
{
    MStatus status;
    MFnEnumAttribute enumAttribute;
    MFnNumericAttribute numericAttribute;
    MFnTypedAttribute typedAttribute;

    aCollisionMode = enumAttribute.create(
        "collisionMode",
        "cmo",
        static_cast<short>(CollisionMode::kSelf),
        &status);
    CHECK_MSTATUS_AND_RETURN_IT(status);
    CHECK_MSTATUS_AND_RETURN_IT(enumAttribute.addField(
        "Self",
        static_cast<short>(CollisionMode::kSelf)));
    CHECK_MSTATUS_AND_RETURN_IT(enumAttribute.addField(
        "External",
        static_cast<short>(CollisionMode::kExternal)));
    CHECK_MSTATUS_AND_RETURN_IT(enumAttribute.addField(
        "Self And External",
        static_cast<short>(CollisionMode::kSelfAndExternal)));
    enumAttribute.setKeyable(true);
    enumAttribute.setStorable(true);
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aCollisionMode));

    aColliderMesh = typedAttribute.create(
        "colliderMesh",
        "clm",
        MFnData::kMesh,
        MObject::kNullObj,
        &status);
    CHECK_MSTATUS_AND_RETURN_IT(status);
    typedAttribute.setArray(true);
    typedAttribute.setUsesArrayDataBuilder(true);
    typedAttribute.setReadable(false);
    typedAttribute.setWritable(true);
    typedAttribute.setStorable(false);
    typedAttribute.setConnectable(true);
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aColliderMesh));

    aCollisionRadius = numericAttribute.create(
        "collisionRadius", "cr", MFnNumericData::kDouble, 0.1, &status);
    CHECK_MSTATUS_AND_RETURN_IT(status);
    numericAttribute.setMin(0.000001);
    numericAttribute.setKeyable(true);
    numericAttribute.setStorable(true);
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aCollisionRadius));

    aFalloffRadius = numericAttribute.create(
        "falloffRadius", "fr", MFnNumericData::kDouble, 1.0, &status);
    CHECK_MSTATUS_AND_RETURN_IT(status);
    numericAttribute.setMin(0.000001);
    numericAttribute.setKeyable(true);
    numericAttribute.setStorable(true);
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aFalloffRadius));

    aMaxPush = numericAttribute.create(
        "maxPush", "mp", MFnNumericData::kDouble, 1.0, &status);
    CHECK_MSTATUS_AND_RETURN_IT(status);
    numericAttribute.setMin(0.0);
    numericAttribute.setKeyable(true);
    numericAttribute.setStorable(true);
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aMaxPush));

    aAdjacencyDepth = numericAttribute.create(
        "adjacencyDepth", "ad", MFnNumericData::kInt, 2, &status);
    CHECK_MSTATUS_AND_RETURN_IT(status);
    numericAttribute.setMin(0);
    numericAttribute.setMax(10);
    numericAttribute.setKeyable(false);
    numericAttribute.setChannelBox(true);
    numericAttribute.setStorable(true);
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aAdjacencyDepth));

    aMaxContacts = numericAttribute.create(
        "maxContacts", "mc", MFnNumericData::kInt, 8, &status);
    CHECK_MSTATUS_AND_RETURN_IT(status);
    numericAttribute.setMin(1);
    numericAttribute.setMax(64);
    numericAttribute.setKeyable(false);
    numericAttribute.setChannelBox(true);
    numericAttribute.setStorable(true);
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aMaxContacts));

    aIterations = numericAttribute.create(
        "iterations", "it", MFnNumericData::kInt, 4, &status);
    CHECK_MSTATUS_AND_RETURN_IT(status);
    numericAttribute.setMin(1);
    numericAttribute.setMax(100);
    numericAttribute.setKeyable(true);
    numericAttribute.setStorable(true);
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aIterations));

    aStiffness = numericAttribute.create(
        "stiffness", "stf", MFnNumericData::kDouble, 1.0, &status);
    CHECK_MSTATUS_AND_RETURN_IT(status);
    numericAttribute.setMin(0.0);
    numericAttribute.setMax(1.0);
    numericAttribute.setKeyable(true);
    numericAttribute.setStorable(true);
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aStiffness));

    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aCollisionMode, outputGeom));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aColliderMesh, outputGeom));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aCollisionRadius, outputGeom));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aFalloffRadius, outputGeom));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aMaxPush, outputGeom));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aAdjacencyDepth, outputGeom));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aMaxContacts, outputGeom));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aIterations, outputGeom));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aStiffness, outputGeom));

    return MS::kSuccess;
}

MStatus SelfCollisionDeformer::deform(
    MDataBlock& dataBlock,
    MItGeometry& geometryIterator,
    const MMatrix& localToWorldMatrix,
    unsigned int geometryIndex)
{
    (void)geometryIterator;
    (void)localToWorldMatrix;
    (void)geometryIndex;

    // The CPU implementation remains pass-through at this milestone.
    // Reading scalar inputs validates the final DG contract.
    const float envelopeValue = dataBlock.inputValue(envelope).asFloat();
    const short collisionMode = dataBlock.inputValue(aCollisionMode).asShort();
    const double collisionRadius = dataBlock.inputValue(aCollisionRadius).asDouble();
    const double falloffRadius = dataBlock.inputValue(aFalloffRadius).asDouble();
    const double maxPush = dataBlock.inputValue(aMaxPush).asDouble();
    const int adjacencyDepth = dataBlock.inputValue(aAdjacencyDepth).asInt();
    const int maxContacts = dataBlock.inputValue(aMaxContacts).asInt();
    const int iterations = dataBlock.inputValue(aIterations).asInt();
    const double stiffness = dataBlock.inputValue(aStiffness).asDouble();

    (void)envelopeValue;
    (void)collisionMode;
    (void)collisionRadius;
    (void)falloffRadius;
    (void)maxPush;
    (void)adjacencyDepth;
    (void)maxContacts;
    (void)iterations;
    (void)stiffness;

    return MS::kSuccess;
}

MObject SelfCollisionDeformer::getFixedSetupData(
    const MString& name,
    unsigned int geometryIndex)
{
    if (name != selfcol::topology::MeshTopology::kBufferName) {
        return MObject::kNullObj;
    }

    MStatus status;
    MPlug inputArrayPlug(thisMObject(), input);
    MPlug inputElementPlug =
        inputArrayPlug.elementByLogicalIndex(geometryIndex, &status);
    if (!status) {
        return MObject::kNullObj;
    }

    MPlug inputGeometryPlug = inputElementPlug.child(inputGeom, &status);
    if (!status) {
        return MObject::kNullObj;
    }

    MObject meshData;
    status = inputGeometryPlug.getValue(meshData);
    if (!status || meshData.isNull()) {
        return MObject::kNullObj;
    }

    int adjacencyDepth = 2;
    MPlug adjacencyPlug(thisMObject(), aAdjacencyDepth);
    status = adjacencyPlug.getValue(adjacencyDepth);
    if (!status) {
        return MObject::kNullObj;
    }

    return selfcol::topology::MeshTopology::buildPackedData(
        meshData,
        static_cast<unsigned int>(adjacencyDepth),
        &status);
}
