#include "SelfCollisionDeformer.h"

#include <maya/MFnPlugin.h>
#include <maya/MGlobal.h>

MStatus initializePlugin(MObject pluginObject)
{
    MFnPlugin plugin(pluginObject, "SelfCol", "0.1.0", "Any");
    const MStatus status = plugin.registerNode(
        SelfCollisionDeformer::kTypeName,
        SelfCollisionDeformer::kTypeId,
        SelfCollisionDeformer::creator,
        SelfCollisionDeformer::initialize,
        MPxNode::kDeformerNode);

    if (!status) {
        status.perror("Failed to register selfCollisionDeformer");
        return status;
    }

    MGlobal::displayInfo("SelfCol 0.1.0 loaded.");
    return MS::kSuccess;
}

MStatus uninitializePlugin(MObject pluginObject)
{
    MFnPlugin plugin(pluginObject);
    const MStatus status = plugin.deregisterNode(SelfCollisionDeformer::kTypeId);
    if (!status) {
        status.perror("Failed to deregister selfCollisionDeformer");
        return status;
    }

    MGlobal::displayInfo("SelfCol unloaded.");
    return MS::kSuccess;
}
