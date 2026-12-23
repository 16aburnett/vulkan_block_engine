#include "terrain_generation.hpp"

#include <memory>

namespace vox {

std::shared_ptr<ChunkData> generateFlatTerrain(int32_t chunkIndexX, int32_t chunkIndexZ) {
    auto chunkData = std::make_shared<ChunkData>();

    // Generate simple terrain by setting block IDs for each subchunk
    for (int i = 0; i < SUBCHUNK_SIZE; ++i) {
        for (int k = 0; k < SUBCHUNK_SIZE; ++k) {
            int y = 5;
            chunkData->setBlockId(i, y, k, BlockId::Grass);
            for (int j = 0; j < 3; ++j) {
                chunkData->setBlockId(i, y - j - 1, k, BlockId::Dirt);
            }
            for (int j = y - 4; j >= 0; --j) {
                chunkData->setBlockId(i, j, k, BlockId::Stone);
            }
        }
    }

    return chunkData;
}

std::shared_ptr<ChunkData> generateSimpleTerrain(int32_t chunkIndexX, int32_t chunkIndexZ) {
    auto chunkData = std::make_shared<ChunkData>();

    // Generate simple terrain by setting block IDs for each subchunk
    for (int i = 0; i < SUBCHUNK_SIZE; ++i) {
        for (int k = 0; k < SUBCHUNK_SIZE; ++k) {
            int y = 5 + i + k;
            chunkData->setBlockId(i, y, k, BlockId::Grass);
            for (int j = 0; j < 3; ++j) {
                chunkData->setBlockId(i, y - j - 1, k, BlockId::Dirt);
            }
            for (int j = y - 4; j >= 0; --j) {
                chunkData->setBlockId(i, j, k, BlockId::Stone);
            }
        }
    }

    return chunkData;
}

} // namespace vox