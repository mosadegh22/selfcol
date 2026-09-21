#include "topology/MeshTopology.h"

#include <algorithm>
#include <cstdint>
#include <unordered_set>
#include <vector>

#include <maya/MFnIntArrayData.h>
#include <maya/MFnMesh.h>
#include <maya/MIntArray.h>

namespace selfcol::topology {

const MString MeshTopology::kBufferName("selfcolTopology");

namespace {

constexpr int kMagic = 0x53434F4C; // "SCOL"
constexpr int kVersion = 1;
constexpr unsigned int kHeaderSize = 7;

void setStatus(MStatus* destination, const MStatus& value)
{
    if (destination) {
        *destination = value;
    }
}

} // namespace

MObject MeshTopology::buildPackedData(
    const MObject& meshData,
    unsigned int adjacencyDepth,
    MStatus* returnStatus)
{
    MStatus status;
    MFnMesh mesh(meshData, &status);
    if (!status) {
        setStatus(returnStatus, status);
        return MObject::kNullObj;
    }

    MIntArray trianglesPerPolygon;
    MIntArray triangleIndices;
    status = mesh.getTriangles(trianglesPerPolygon, triangleIndices);
    if (!status) {
        setStatus(returnStatus, status);
        return MObject::kNullObj;
    }

    const unsigned int vertexCount = mesh.numVertices(&status);
    if (!status) {
        setStatus(returnStatus, status);
        return MObject::kNullObj;
    }

    const unsigned int triangleCount = triangleIndices.length() / 3;
    std::vector<std::vector<unsigned int>> vertexNeighbors(vertexCount);
    std::vector<std::vector<unsigned int>> incidentTriangles(vertexCount);

    for (unsigned int triangle = 0; triangle < triangleCount; ++triangle) {
        const unsigned int a = static_cast<unsigned int>(triangleIndices[triangle * 3]);
        const unsigned int b = static_cast<unsigned int>(triangleIndices[triangle * 3 + 1]);
        const unsigned int c = static_cast<unsigned int>(triangleIndices[triangle * 3 + 2]);

        if (a >= vertexCount || b >= vertexCount || c >= vertexCount) {
            setStatus(returnStatus, MS::kFailure);
            return MObject::kNullObj;
        }

        incidentTriangles[a].push_back(triangle);
        incidentTriangles[b].push_back(triangle);
        incidentTriangles[c].push_back(triangle);

        vertexNeighbors[a].push_back(b);
        vertexNeighbors[a].push_back(c);
        vertexNeighbors[b].push_back(a);
        vertexNeighbors[b].push_back(c);
        vertexNeighbors[c].push_back(a);
        vertexNeighbors[c].push_back(b);
    }

    for (auto& neighbors : vertexNeighbors) {
        std::sort(neighbors.begin(), neighbors.end());
        neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());
    }

    std::vector<int> exclusionOffsets(vertexCount + 1, 0);
    std::vector<int> exclusionTriangles;
    std::vector<unsigned int> frontier;
    std::vector<unsigned int> nextFrontier;
    std::vector<std::uint8_t> visited(vertexCount, 0);

    for (unsigned int vertex = 0; vertex < vertexCount; ++vertex) {
        std::fill(visited.begin(), visited.end(), 0);
        frontier.clear();
        frontier.push_back(vertex);
        visited[vertex] = 1;

        std::unordered_set<unsigned int> excluded;

        for (unsigned int depth = 0; depth <= adjacencyDepth; ++depth) {
            nextFrontier.clear();

            for (const unsigned int currentVertex : frontier) {
                for (const unsigned int triangle : incidentTriangles[currentVertex]) {
                    excluded.insert(triangle);
                }

                if (depth == adjacencyDepth) {
                    continue;
                }

                for (const unsigned int neighbor : vertexNeighbors[currentVertex]) {
                    if (!visited[neighbor]) {
                        visited[neighbor] = 1;
                        nextFrontier.push_back(neighbor);
                    }
                }
            }

            frontier.swap(nextFrontier);
            if (frontier.empty()) {
                break;
            }
        }

        std::vector<unsigned int> sortedExcluded(excluded.begin(), excluded.end());
        std::sort(sortedExcluded.begin(), sortedExcluded.end());
        for (const unsigned int triangle : sortedExcluded) {
            exclusionTriangles.push_back(static_cast<int>(triangle));
        }
        exclusionOffsets[vertex + 1] =
            static_cast<int>(exclusionTriangles.size());
    }

    MIntArray packed;
    packed.setLength(
        kHeaderSize +
        triangleIndices.length() +
        static_cast<unsigned int>(exclusionOffsets.size()) +
        static_cast<unsigned int>(exclusionTriangles.size()));

    unsigned int cursor = 0;
    packed[cursor++] = kMagic;
    packed[cursor++] = kVersion;
    packed[cursor++] = static_cast<int>(vertexCount);
    packed[cursor++] = static_cast<int>(triangleCount);
    packed[cursor++] = static_cast<int>(triangleIndices.length());
    packed[cursor++] = static_cast<int>(exclusionOffsets.size());
    packed[cursor++] = static_cast<int>(exclusionTriangles.size());

    for (unsigned int index = 0; index < triangleIndices.length(); ++index) {
        packed[cursor++] = triangleIndices[index];
    }
    for (const int offset : exclusionOffsets) {
        packed[cursor++] = offset;
    }
    for (const int triangle : exclusionTriangles) {
        packed[cursor++] = triangle;
    }

    MFnIntArrayData arrayData;
    MObject result = arrayData.create(packed, &status);
    setStatus(returnStatus, status);
    return status ? result : MObject::kNullObj;
}

} // namespace selfcol::topology
