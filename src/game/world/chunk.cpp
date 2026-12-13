#include "chunk.hpp"

namespace vox {

Chunk::Chunk(VoxDevice &device, World& world, int chunkIndexX, int chunkIndexZ, VoxTexture& textureAtlas, BufferDeletionQueue& bufferDeletionQueue)
    : device(device), world(world), chunkIndexX(chunkIndexX), chunkIndexZ(chunkIndexZ), textureAtlas(textureAtlas), bufferDeletionQueue(bufferDeletionQueue) {
        initializeSubchunks();
}

void Chunk::initializeSubchunks() {
    for (int i = 0; i < SUBCHUNKS_PER_CHUNK; ++i) {
        subchunks[i] = std::make_unique<Subchunk>(device, world, chunkIndexX, i, chunkIndexZ, textureAtlas, bufferDeletionQueue);
    }
}

void Chunk::generateMeshes() {
    for (auto &subchunk : subchunks) {
        if (subchunk) {
            subchunk->generateMesh();
        }
    }
    setNeedsMeshGeneration(false);
}

void Chunk::disposeMeshes(uint32_t currentFrame) {
    for (auto &subchunk : subchunks) {
        if (subchunk) {
            subchunk->disposeMesh(currentFrame);
        }
    }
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