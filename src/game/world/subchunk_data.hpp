#pragma once

#include "block_id.hpp"
#include "world_common.hpp"

#include <array>

namespace vox {

struct SubchunkData {
    // Stores the block IDs for this subchunk in a 3D array flattened into 1D
    // Zero-initialize all block IDs to Air
    std::array<BlockId, SUBCHUNK_SIZE * SUBCHUNK_SIZE * SUBCHUNK_SIZE> blockIds{};
    const BlockId getBlockId(int localX, int localY, int localZ) const {
        return blockIds[localY * SUBCHUNK_SIZE * SUBCHUNK_SIZE + localZ * SUBCHUNK_SIZE + localX];
    }
    void setBlockId(int localX, int localY, int localZ, BlockId blockId) {
        blockIds[localY * SUBCHUNK_SIZE * SUBCHUNK_SIZE + localZ * SUBCHUNK_SIZE + localX] = blockId;
    }
};

} // namespace vox
