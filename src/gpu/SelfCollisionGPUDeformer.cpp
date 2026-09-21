#include "gpu/SelfCollisionGPUDeformer.h"
#include "SelfCollisionDeformer.h"
#include "topology/MeshTopology.h"

#include <algorithm>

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

    if (!mHashKernel.get()) {
        const MString hashKernelFile = sKernelDirectory + "/build_spatial_hash.cl";
        mHashKernel = MOpenCLInfo::getOpenCLKernel(
            hashKernelFile,
            "selfcol_build_spatial_hash");
        if (mHashKernel.isNull()) {
            MGlobal::displayError("SelfCol GPU: could not compile build_spatial_hash.cl");
            return kDeformerFailure;
        }

        std::size_t returnedSize = 0;
        error = clGetKernelWorkGroupInfo(
            mHashKernel.get(),
            MOpenCLInfo::getOpenCLDeviceId(),
            CL_KERNEL_WORK_GROUP_SIZE,
            sizeof(std::size_t),
            &mHashLocalWorkSize,
            &returnedSize);
        MOpenCLInfo::checkCLErrorStatus(error);

        if (error != CL_SUCCESS || returnedSize == 0 || mHashLocalWorkSize == 0) {
            return kDeformerFailure;
        }
    }

    if (!mHashBuffersInitialized) {
        const cl_context context = MOpenCLInfo::getOpenCLContext();
        mHashKeys = MOpenCLBuffer(context, CL_MEM_READ_WRITE);
        mHashVertexIndices = MOpenCLBuffer(context, CL_MEM_READ_WRITE);
        mHashBuffersInitialized = true;
    }

    const std::size_t hashBufferBytes =
        static_cast<std::size_t>(vertexCount) * sizeof(cl_uint);
    error = mHashKeys.ensureBufferSize(hashBufferBytes);
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }
    error = mHashVertexIndices.ensureBufferSize(hashBufferBytes);
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }

    const float collisionRadius = static_cast<float>(
        dataBlock.inputValue(SelfCollisionDeformer::aCollisionRadius).asDouble());
    const float cellSize = std::max(collisionRadius * 2.0f, 1.0e-6f);

    const std::size_t hashRemainder = vertexCount % mHashLocalWorkSize;
    const std::size_t hashGlobalWorkSize = hashRemainder == 0
        ? vertexCount
        : vertexCount + (mHashLocalWorkSize - hashRemainder);

    unsigned int hashArgumentIndex = 0;
    error = clSetKernelArg(
        mHashKernel.get(),
        hashArgumentIndex++,
        sizeof(cl_mem),
        const_cast<void*>(static_cast<const void*>(
            mHashKeys.buffer().getReadOnlyRef())));
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }
    error = clSetKernelArg(
        mHashKernel.get(),
        hashArgumentIndex++,
        sizeof(cl_mem),
        const_cast<void*>(static_cast<const void*>(
            mHashVertexIndices.buffer().getReadOnlyRef())));
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }
    error = clSetKernelArg(
        mHashKernel.get(),
        hashArgumentIndex++,
        sizeof(cl_mem),
        const_cast<void*>(static_cast<const void*>(
            inputPositions.buffer().getReadOnlyRef())));
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }
    error = clSetKernelArg(
        mHashKernel.get(),
        hashArgumentIndex++,
        sizeof(cl_uint),
        const_cast<cl_uint*>(&vertexCount));
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }
    error = clSetKernelArg(
        mHashKernel.get(),
        hashArgumentIndex++,
        sizeof(float),
        const_cast<float*>(&cellSize));
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
    }

    cl_event hashInputEvents[1] = {nullptr};
    cl_uint hashInputEventCount = 0;
    if (inputPositions.bufferReadyEvent().get()) {
        hashInputEvents[hashInputEventCount++] =
            inputPositions.bufferReadyEvent().get();
    }

    MAutoCLEvent hashFinishedEvent;
    error = clEnqueueNDRangeKernel(
        MOpenCLInfo::getMayaDefaultOpenCLCommandQueue(),
        mHashKernel.get(),
        1,
        nullptr,
        &hashGlobalWorkSize,
        &mHashLocalWorkSize,
        hashInputEventCount,
        hashInputEventCount ? hashInputEvents : nullptr,
        hashFinishedEvent.getReferenceForAssignment());
    MOpenCLInfo::checkCLErrorStatus(error);
    if (error != CL_SUCCESS) {
        return kDeformerFailure;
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

    cl_event inputEvents[3] = {nullptr, nullptr, nullptr};
    cl_uint inputEventCount = 0;
    if (inputPositions.bufferReadyEvent().get()) {
        inputEvents[inputEventCount++] = inputPositions.bufferReadyEvent().get();
    }
    if (mTopologyBuffer.bufferReadyEvent().get()) {
        inputEvents[inputEventCount++] = mTopologyBuffer.bufferReadyEvent().get();
    }
    if (hashFinishedEvent.get()) {
        inputEvents[inputEventCount++] = hashFinishedEvent.get();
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
        message += " ints); spatial hash keys generated for ";
        message += static_cast<int>(vertexCount);
        message += " vertices.";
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
    if (mHashKernel.get()) {
        MOpenCLInfo::releaseOpenCLKernel(mHashKernel);
        mHashKernel.reset();
    }
    mTopologyBuffer.reset();
    mHashKeys.reset();
    mHashVertexIndices.reset();
    mTopologyElementCount = 0;
    mLocalWorkSize = 0;
    mHashLocalWorkSize = 0;
    mHashBuffersInitialized = false;
    mReportedActive = false;
}
