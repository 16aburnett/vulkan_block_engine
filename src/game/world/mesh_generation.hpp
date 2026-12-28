#pragma once

#include "subchunk_data.hpp"
#include "subchunk_vertex.hpp"

#include <memory>

namespace vox {

// Stores data required for generating the mesh of a subchunk
struct SubchunkMeshGenerationData {
    uint32_t x, y, z; // Position of the subchunk in the world
    std::shared_ptr<const SubchunkData> center; // x    , y    , z
    std::shared_ptr<const SubchunkData> up;     // x    , y + 1, z
    std::shared_ptr<const SubchunkData> down;   // x    , y - 1, z
    std::shared_ptr<const SubchunkData> left;   // x - 1, y    , z
    std::shared_ptr<const SubchunkData> right;  // x + 1, y    , z
    std::shared_ptr<const SubchunkData> front;  // x    , y    , z + 1
    std::shared_ptr<const SubchunkData> back;   // x    , y    , z - 1
};

template<typename VertexType>
struct MeshData {
    std::vector<VertexType> vertices;
    std::vector<uint32_t> indices;
};

struct SubchunkMeshData {
    MeshData<SubchunkVertex> solidMesh;
    MeshData<SubchunkWaterVertex> waterMesh;
};

struct MeshGenerationResult {
    int32_t chunkIndexX;
    int32_t subchunkIndex ;
    int32_t chunkIndexZ;
    SubchunkMeshData mesh;
};

SubchunkMeshData generateMesh(const SubchunkMeshGenerationData& meshData);

} // namespace vox