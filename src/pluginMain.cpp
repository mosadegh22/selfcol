#include "SelfCollisionDeformer.h"
#include "gpu/SelfCollisionGPUDeformer.h"

#include <maya/MFnPlugin.h>
#include <maya/MGPUDeformerRegistry.h>
#include <maya/MGlobal.h>

namespace {
const MString kRegistrantId("SelfColGPU");
}

MStatus initializePlugin(MObject pluginObject)
{
    MFnPlugin plugin(pluginObject, "SelfCol", "0.2.0", "Any");

    MStatus status = plugin.registerNode(
        SelfCollisionDeformer::kTypeName,
        SelfCollisionDeformer::kTypeId,
        SelfCollisionDeformer::creator,
        SelfCollisionDeformer::initialize,
        MPxNode::kDeformerNode);

    if (!status) {
        status.perror("Failed to register selfCollisionDeformer");
        return status;
    }

    SelfCollisionGPUDeformer::setKernelDirectory(plugin.loadPath());
    status = MGPUDeformerRegistry::registerGPUDeformerCreator(
        SelfCollisionDeformer::kTypeName,
        kRegistrantId,
        SelfCollisionGPUDeformer::registrationInfo());

    if (!status) {
        status.perror("Failed to register SelfCol GPU override");
        plugin.deregisterNode(SelfCollisionDeformer::kTypeId);
        return status;
    }

    MGlobal::displayInfo("SelfCol 0.2.0 loaded (CPU node + GPU override registered).");
    return MS::kSuccess;
}

MStatus uninitializePlugin(MObject pluginObject)
{
    MStatus status = MGPUDeformerRegistry::deregisterGPUDeformerCreator(
        SelfCollisionDeformer::kTypeName,
        kRegistrantId);
    if (!status) {
        status.perror("Failed to deregister SelfCol GPU override");
        return status;
    }

    MFnPlugin plugin(pluginObject);
    status = plugin.deregisterNode(SelfCollisionDeformer::kTypeId);
    if (!status) {
        status.perror("Failed to deregister selfCollisionDeformer");
        return status;
    }

    MGlobal::displayInfo("SelfCol unloaded.");
    return MS::kSuccess;
}
