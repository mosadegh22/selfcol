#pragma once

#include <cstddef>

#include <maya/MGPUDeformerRegistry.h>
#include <maya/MOpenCLBuffer.h>
#include <maya/MOpenCLInfo.h>
#include <maya/MPxGPUDeformer.h>
#include <maya/MString.h>

class SelfCollisionGPUDeformer final : public MPxGPUDeformer
{
public:
    SelfCollisionGPUDeformer() = default;
    ~SelfCollisionGPUDeformer() override;

    static MGPUDeformerRegistrationInfo* registrationInfo();
    static void setKernelDirectory(const MString& directory);

    DeformerStatus evaluate(
        MDataBlock& dataBlock,
        const MEvaluationNode& evaluationNode,
        const MPlug& outputPlug,
        const MPlugArray& inputPlugs,
        const MGPUDeformerData& inputData,
        MGPUDeformerData& outputData) override;

    void terminate() override;

private:
    static bool validateNodeInGraph(
        MDataBlock& dataBlock,
        const MEvaluationNode& evaluationNode,
        const MPlug& outputPlug,
        MStringArray* messages);

    static bool validateNodeValues(
        MDataBlock& dataBlock,
        const MEvaluationNode& evaluationNode,
        const MPlug& outputPlug,
        MStringArray* messages);

    static MString sKernelDirectory;

    MAutoCLKernel mKernel;
    MAutoCLKernel mHashKernel;

    MOpenCLBuffer mTopologyBuffer;
    MOpenCLBuffer mHashKeys;
    MOpenCLBuffer mHashVertexIndices;

    unsigned int mTopologyElementCount = 0;
    std::size_t mLocalWorkSize = 0;
    std::size_t mHashLocalWorkSize = 0;
    bool mHashBuffersInitialized = false;
    bool mReportedActive = false;
};
