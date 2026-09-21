__kernel void selfcol_build_spatial_hash(
    __global uint* hashKeys,
    __global uint* vertexIndices,
    __global const float* positions,
    const uint vertexCount,
    const float cellSize)
{
    const uint vertexIndex = get_global_id(0);
    if (vertexIndex >= vertexCount) {
        return;
    }

    const uint positionOffset = vertexIndex * 3;
    const float3 position = (float3)(
        positions[positionOffset],
        positions[positionOffset + 1],
        positions[positionOffset + 2]);

    const int3 cell = convert_int3(floor(position / cellSize));
    const uint hash =
        ((uint)cell.x * 73856093u) ^
        ((uint)cell.y * 19349663u) ^
        ((uint)cell.z * 83492791u);

    hashKeys[vertexIndex] = hash;
    vertexIndices[vertexIndex] = vertexIndex;
}
