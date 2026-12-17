#pragma once

#include "subchunk_data.hpp"
#include "world_common.hpp"

#include <memory>

namespace vox {

struct ChunkData {
    std::array<std::shared_ptr<SubchunkData>, SUBCHUNKS_PER_CHUNK> subchunkDatas;
    BlockId getBlockId(int x, int y, int z) const {
        int subchunkIndex = y / SUBCHUNK_SIZE;
        int localY = y % SUBCHUNK_SIZE;
        if (subchunkIndex < 0 || subchunkIndex >= SUBCHUNKS_PER_CHUNK) {
            return BlockId::Air; // or some default BlockId
        }
        return subchunkDatas[subchunkIndex]->getBlockId(x, localY, z);
    }
    void setBlockId(int x, int y, int z, BlockId blockId) {
        int subchunkIndex = y / SUBCHUNK_SIZE;
        int localY = y % SUBCHUNK_SIZE;
        // Ensure y is in bounds
        if (subchunkIndex < 0 || subchunkIndex >= SUBCHUNKS_PER_CHUNK) {
            return; // or handle error
        }
        // Ensure the subchunk exists, create it if necessary
        if (!subchunkDatas[subchunkIndex]) {
            subchunkDatas[subchunkIndex] = std::make_shared<SubchunkData>();
        }
        subchunkDatas[subchunkIndex]->setBlockId(x, localY, z, blockId);
    }
};

} // namespace vox