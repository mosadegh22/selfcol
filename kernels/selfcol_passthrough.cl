__kernel void selfcol_passthrough(
    __global float* outputPositions,
    __global const float* inputPositions,
    const uint vertexCount)
{
    const uint vertexIndex = get_global_id(0);
    if (vertexIndex >= vertexCount) {
        return;
    }

    const uint offset = vertexIndex * 3;
    outputPositions[offset] = inputPositions[offset];
    outputPositions[offset + 1] = inputPositions[offset + 1];
    outputPositions[offset + 2] = inputPositions[offset + 2];
}
