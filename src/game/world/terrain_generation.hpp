#pragma once

#include "chunk_data.hpp"

#include <cstdint>

namespace vox {

/// The result of terrain generation for a specific chunk
/// @param chunkIndexX The X index of the chunk
/// @param chunkIndexZ The Z index of the chunk
/// @param chunkData The generated chunk data
struct TerrainGenerationResultData {
    int32_t chunkIndexX;
    int32_t chunkIndexZ;
    std::shared_ptr<ChunkData> chunkData;
};

std::shared_ptr<ChunkData> generateFlatTerrain(int32_t chunkIndexX, int32_t chunkIndexZ);
std::shared_ptr<ChunkData> generateSimpleTerrain(int32_t chunkIndexX, int32_t chunkIndexZ);

} // namespace vox
