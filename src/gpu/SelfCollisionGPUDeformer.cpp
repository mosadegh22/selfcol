#include "gpu/SelfCollisionGPUDeformer.h"
#include "topology/MeshTopology.h"

#include <maya/MGlobal.h>
#include <maya/MPlugArray.h>
#include <maya/MStringArray.h>

#include <clew/clew.h>

MString SelfCollisionGPUDeformer::sKernelDirectory;

namespace {

class SelfCollisionGPURegistrationInfo final : public MGPUDeformerRegistrationInfo
{
public:
    MPxGPUDeformer* createGPUDeformer() override
    {
        return new SelfCollisionGPUDeformer();
    }

    bool validateNodeInGraph(
        MDataBlock& dataBlock,
        const MEvaluationNode& evaluationNode,
        const MPlug& outputPlug,
        MStringArray* messages) override
    {
        return SelfCollisionGPUDeformer::registrationInfo() != nullptr &&
            validate(dataBlock, evaluationNode, outputPlug, messages, true);
    }

    bool validateNodeValues(
        MDataBlock& dataBlock,
        const MEvaluationNode& evaluationNode,
        const MPlug& outputPlug,
        MStringArray* messages) override
    {
        return validate(dataBlock, evaluationNode, outputPlug, messages, false);
    }

private:
    static bool validate(
        MDataBlock& dataBlock,
        const MEvaluationNode& evaluationNode,
        const MPlug& outputPlug,
        MStringArray* messages,
        bool graphValidation)
    {
        (void)dataBlock;
        (void)evaluationNode;
        (void)outputPlug;
        (void)messages;
        (void)graphValidation;
        return true;
    }
};

} // namespace

SelfCollisionGPUDeformer::~SelfCollisionGPUDeformer()
{
    terminate();
}

MGPUDeformerRegistrationInfo* SelfCollisionGPUDeformer::registrationInfo()
{
    static SelfCollisionGPURegistrationInfo registration;
    return &registration;
}

void SelfCollisionGPUDeformer::setKernelDirectory(const MString& directory)
{
    sKernelDirectory = directory;
}

bool SelfCollisionGPUDeformer::validateNodeInGraph(
    MDataBlock& dataBlock,
    const MEvaluationNode& evaluationNode,
    const MPlug& outputPlug,
    MStringArray* messages)
{
    (void)dataBlock;
    (void)evaluationNode;
    (void)outputPlug;
    (void)messages;
    return true;
}

bool SelfCollisionGPUDeformer::validateNodeValues(
    MDataBlock& dataBlock,
    const MEvaluationNode& evaluationNode,
    const MPlug& outputPlug,
    MStringArray* messages)
{
    (void)dataBlock;
    (void)evaluationNode;
    (void)outputPlug;
    (void)messages;
    return true;
}

MPxGPUDeformer::DeformerStatus SelfCollisionGPUDeformer::evaluate(
    MDataBlock& dataBlock,
    const MEvaluationNode& evaluationNode,
    const MPlug& outputPlug,
    const MPlugArray& inputPlugs,
    const MGPUDeformerData& inputData,
    MGPUDeformerData& outputData)
{
    (void)dataBlock;
    (void)evaluationNode;
    (void)outputPlug;

    if (inputPlugs.length() != 1) {
        return kDeformerFailure;
    }

    const MPlug& inputPlug = inputPlugs[0];
    const MGPUDeformerBuffer inputPositions =
        inputData.getBuffer(MPxGPUDeformer::sPositionsName(), inputPlug);
    MGPUDeformerBuffer outputPositions = createOutputBuffer(inputPositions);

    if (!inputPositions.isValid() || !outputPositions.isValid()) {
        return kDeformerFailure;
    }

    const cl_uint vertexCount = inputPositions.elementCount();
    if (vertexCount == 0) {
        outputData.setBuffer(outputPositions);
        return kDeformerSuccess;
    }

    cl_int error = CL_SUCCESS;

    error = uploadFixedSetupData(
        selfcol::topology::MeshTopology::kBufferName,
        mTopologyBuffer,
        error,
        &mTopologyElementCount);
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS || mTopologyElementCount < 7) {
        MGlobal::displayError("SelfCol GPU: topology buffer upload failed.");
        return kDeformerFailure;
    }

    if (!mKernel.get()) {
        const MString kernelFile = sKernelDirectory + "/selfcol_passthrough.cl";
        mKernel = MOpenCLInfo::getOpenCLKernel(kernelFile, "selfcol_passthrough");
        if (mKernel.isNull()) {
            MGlobal::displayError("SelfCol GPU: could not compile selfcol_passthrough.cl");
            return kDeformerFailure;
        }

        std::size_t returnedSize = 0;
        error = clGetKernelWorkGroupInfo(
            mKernel.get(),
            MOpenCLInfo::getOpenCLDeviceId(),
            CL_KERNEL_WORK_GROUP_SIZE,
            sizeof(std::size_t),
            &mLocalWorkSize,
            &returnedSize);
        MOpenCLInfo::checkCLErrorStatus(error);

        if (error != CL_SUCCESS || returnedSize == 0 || mLocalWorkSize == 0) {
            return kDeformerFailure;
        }
    }

    const std::size_t remainder = vertexCount % mLocalWorkSize;
    const std::size_t globalWorkSize = remainder == 0
        ? vertexCount
        : vertexCount + (mLocalWorkSize - remainder);

    unsigned int argumentIndex = 0;
    error = clSetKernelArg(
        mKernel.get(),
        argumentIndex++,
        sizeof(cl_mem),
        const_cast<void*>(static_cast<const void*>(
            outputPositions.buffer().getReadOnlyRef())));
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }

    error = clSetKernelArg(
        mKernel.get(),
        argumentIndex++,
        sizeof(cl_mem),
        const_cast<void*>(static_cast<const void*>(
            inputPositions.buffer().getReadOnlyRef())));
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }

    error = clSetKernelArg(
        mKernel.get(),
        argumentIndex++,
        sizeof(cl_uint),
        const_cast<cl_uint*>(&vertexCount));
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }

    error = clSetKernelArg(
        mKernel.get(),
        argumentIndex++,
        sizeof(cl_mem),
        const_cast<void*>(static_cast<const void*>(
            mTopologyBuffer.buffer().getReadOnlyRef())));
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }

    error = clSetKernelArg(
        mKernel.get(),
        argumentIndex++,
        sizeof(cl_uint),
        &mTopologyElementCount);
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }

    cl_event inputEvents[2] = {nullptr, nullptr};
    cl_uint inputEventCount = 0;
    if (inputPositions.bufferReadyEvent().get()) {
        inputEvents[inputEventCount++] = inputPositions.bufferReadyEvent().get();
    }
    if (mTopologyBuffer.bufferReadyEvent().get()) {
        inputEvents[inputEventCount++] = mTopologyBuffer.bufferReadyEvent().get();
    }

    MAutoCLEvent kernelFinishedEvent;
    error = clEnqueueNDRangeKernel(
        MOpenCLInfo::getMayaDefaultOpenCLCommandQueue(),
        mKernel.get(),
        1,
        nullptr,
        &globalWorkSize,
        &mLocalWorkSize,
        inputEventCount,
        inputEventCount ? inputEvents : nullptr,
        kernelFinishedEvent.getReferenceForAssignment());
    MOpenCLInfo::checkCLErrorStatus(error);

    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }

    outputPositions.setBufferReadyEvent(kernelFinishedEvent);
    outputData.setBuffer(outputPositions);

    if (!mReportedActive) {
        MString message("SelfCol GPU active: topology buffer uploaded (");
        message += static_cast<int>(mTopologyElementCount);
        message += " ints) and validated by OpenCL.";
        MGlobal::displayInfo(message);
        mReportedActive = true;
    }

    return kDeformerSuccess;
}

void SelfCollisionGPUDeformer::terminate()
{
    if (mKernel.get()) {
        MOpenCLInfo::releaseOpenCLKernel(mKernel);
        mKernel.reset();
    }
    mTopologyBuffer.reset();
    mTopologyElementCount = 0;
    mLocalWorkSize = 0;
    mReportedActive = false;
}
