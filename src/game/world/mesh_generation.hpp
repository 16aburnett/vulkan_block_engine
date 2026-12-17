#pragma once

#include "subchunk_data.hpp"
#include "subchunk_vertex.hpp"

#include <memory>

namespace vox {

// Stores data required for generating the mesh of a subchunk
struct SubchunkMeshGenerationData {
    uint32_t x, y, z; // Position of the subchunk in the world
    std::shared_ptr<SubchunkData> center; // x    , y    , z
    std::shared_ptr<SubchunkData> up;     // x    , y + 1, z
    std::shared_ptr<SubchunkData> down;   // x    , y - 1, z
    std::shared_ptr<SubchunkData> left;   // x - 1, y    , z
    std::shared_ptr<SubchunkData> right;  // x + 1, y    , z
    std::shared_ptr<SubchunkData> front;  // x    , y    , z + 1
    std::shared_ptr<SubchunkData> back;   // x    , y    , z - 1
};

struct SubchunkMesh {
    std::vector<SubchunkVertex> vertices;
    std::vector<uint32_t> indices;
};

SubchunkMesh generateMesh(const SubchunkMeshGenerationData& meshData);

} // namespace vox