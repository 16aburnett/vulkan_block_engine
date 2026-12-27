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
        // FIXME: For performance, we really should not have these checks here.
        // C++ standard is leave checks for the caller
        // Ensure x is in bounds
        if (x < 0 || x >= CHUNK_SIZE) {
            return BlockId::Air;
        }
        // Ensure z is in bounds
        if (z < 0 || z >= CHUNK_SIZE) {
            return BlockId::Air;
        }
        // Ensure y is in bounds for subchunk index
        if (subchunkIndex < 0 || subchunkIndex >= SUBCHUNKS_PER_CHUNK) {
            return BlockId::Air;
        }
        // Ensure subchunks exists
        if (!subchunkDatas[subchunkIndex]) {
            return BlockId::Air;
        }
        return subchunkDatas[subchunkIndex]->getBlockId(x, localY, z);
    }
    void setBlockId(int x, int y, int z, BlockId blockId) {
        int subchunkIndex = y / SUBCHUNK_SIZE;
        int localY = y % SUBCHUNK_SIZE;
        // Ensure x is in bounds
        if (x < 0 || x >= CHUNK_SIZE) {
            return; // or handle error
        }
        // Ensure z is in bounds
        if (z < 0 || z >= CHUNK_SIZE) {
            return; // or handle error
        }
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