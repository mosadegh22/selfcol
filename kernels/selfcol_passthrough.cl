#define SELFCOL_TOPOLOGY_MAGIC 0x53434F4C
#define SELFCOL_TOPOLOGY_VERSION 1
#define SELFCOL_TOPOLOGY_HEADER_SIZE 7

__kernel void selfcol_passthrough(
    __global float* outputPositions,
    __global const float* inputPositions,
    const uint vertexCount,
    __global const int* topology,
    const uint topologyElementCount)
{
    const uint vertexIndex = get_global_id(0);
    if (vertexIndex >= vertexCount) {
        return;
    }

    const uint offset = vertexIndex * 3;

    const int topologyIsValid =
        topologyElementCount >= SELFCOL_TOPOLOGY_HEADER_SIZE &&
        topology[0] == SELFCOL_TOPOLOGY_MAGIC &&
        topology[1] == SELFCOL_TOPOLOGY_VERSION &&
        topology[2] == (int)vertexCount;

    if (!topologyIsValid) {
        outputPositions[offset] = 0.0f;
        outputPositions[offset + 1] = 0.0f;
        outputPositions[offset + 2] = 0.0f;
        return;
    }

    outputPositions[offset] = inputPositions[offset];
    outputPositions[offset + 1] = inputPositions[offset + 1];
    outputPositions[offset + 2] = inputPositions[offset + 2];
}
