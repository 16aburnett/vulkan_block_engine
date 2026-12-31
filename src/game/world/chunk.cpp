#include "chunk.hpp"

namespace vox {

Chunk::Chunk(int chunkIndexX, int chunkIndexZ)
    : chunkIndexX(chunkIndexX), chunkIndexZ(chunkIndexZ) {
        initializeSubchunks();
}

void Chunk::initializeSubchunks() {
    for (int i = 0; i < SUBCHUNKS_PER_CHUNK; ++i) {
        subchunks[i] = std::make_unique<Subchunk>(chunkIndexX, i, chunkIndexZ);
    }
}

bool Chunk::hasSubchunksThatNeedMeshGeneration() const {
    // FIXME: We should probably just use a counter to track this
    // uint8_t dirtyOrEmptySubchunkCount = 16
    // And just decrement it whenever a subchunk gets its mesh generated
    // Might be better than searching through all subchunks every frame, for every chunk
    for (const auto &subchunk : subchunks) {
        if (subchunk && subchunk->getState() == SubchunkState::NoMesh) {
            return true;
        }
    }
    return false;
}

bool Chunk::hasSubchunksThatNeedToUploadMesh() const {
    // FIXME: We should probably just use a counter to track this
    // uint8_t dirtyOrEmptySubchunkCount = 16
    // And just decrement it whenever a subchunk gets its mesh generated
    // Might be better than searching through all subchunks every frame, for every chunk
    for (const auto &subchunk : subchunks) {
        if (subchunk && subchunk->getState() == SubchunkState::MeshReadyNotUploaded) {
            return true;
        }
    }
    return false;
}

void Chunk::update() {
    for (auto &subchunk : subchunks) {
        if (subchunk) {
            subchunk->update();
        }
    }
}

BlockId Chunk::getBlockId(int localX, int localY, int localZ) {
    int subchunkIndex = localY / SUBCHUNK_SIZE;
    if (subchunkIndex >= 0 && subchunkIndex < SUBCHUNKS_PER_CHUNK) {
        if (subchunks[subchunkIndex]) {
            int subchunkLocalX = localX;
            int subchunkLocalY = localY % SUBCHUNK_SIZE;
            int subchunkLocalZ = localZ;
            return subchunks[subchunkIndex]->getBlockId(subchunkLocalX, subchunkLocalY, subchunkLocalZ);
        }
    }
    return BlockId::Air; // Default return if out of bounds or subchunk doesn't exist
}

void Chunk::setBlockId(int localX, int localY, int localZ, BlockId blockId) {
    int subchunkIndex = localY / SUBCHUNK_SIZE;
    if (subchunkIndex >= 0 && subchunkIndex < SUBCHUNKS_PER_CHUNK) {
        if (subchunks[subchunkIndex]) {
            int subchunkLocalX = localX;
            int subchunkLocalY = localY % SUBCHUNK_SIZE;
            int subchunkLocalZ = localZ;
            subchunks[subchunkIndex]->setBlockId(subchunkLocalX, subchunkLocalY, subchunkLocalZ, blockId);
        }
        // We may need to handle the case when a block is placed in a subchunk that doesn't exist yet
    }
}

} // namespace vox