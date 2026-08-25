#include "SelfCollisionDeformer.h"

#include <algorithm>

#include <maya/MDataBlock.h>
#include <maya/MDataHandle.h>
#include <maya/MFnNumericAttribute.h>
#include <maya/MItGeometry.h>
#include <maya/MMatrix.h>

const MString SelfCollisionDeformer::kTypeName("selfCollisionDeformer");

// Development-only ID. Obtain a unique Autodesk ID before public distribution.
const MTypeId SelfCollisionDeformer::kTypeId(0x0013B1C0);

MObject SelfCollisionDeformer::aCollisionRadius;
MObject SelfCollisionDeformer::aIterations;
MObject SelfCollisionDeformer::aStiffness;

void* SelfCollisionDeformer::creator()
{
    return new SelfCollisionDeformer();
}

MStatus SelfCollisionDeformer::initialize()
{
    MStatus status;
    MFnNumericAttribute numericAttribute;

    aCollisionRadius = numericAttribute.create(
        "collisionRadius", "cr", MFnNumericData::kDouble, 0.1, &status);
    CHECK_MSTATUS_AND_RETURN_IT(status);
    numericAttribute.setMin(0.000001);
    numericAttribute.setKeyable(true);
    numericAttribute.setStorable(true);
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aCollisionRadius));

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

    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aCollisionRadius, outputGeom));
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

    // Phase 01 deliberately passes geometry through unchanged.
    // Reading inputs validates the DG contract and keeps future solver wiring stable.
    const float envelopeValue = dataBlock.inputValue(envelope).asFloat();
    const double radius = dataBlock.inputValue(aCollisionRadius).asDouble();
    const int iterations = dataBlock.inputValue(aIterations).asInt();
    const double stiffness = dataBlock.inputValue(aStiffness).asDouble();

    (void)envelopeValue;
    (void)radius;
    (void)iterations;
    (void)stiffness;

    return MS::kSuccess;
}
