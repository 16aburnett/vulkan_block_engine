#include "subchunk.hpp"

#include "block_id.hpp"

namespace vox {

Subchunk::Subchunk(int chunkIndexX, int subchunkIndexY, int chunkIndexZ)
    : chunkIndexX(chunkIndexX), subchunkIndexY(subchunkIndexY), chunkIndexZ(chunkIndexZ) {
    // Initialize the world-space AABB for this subchunk
    aabbMin = glm::vec3(chunkIndexX * CHUNK_SIZE, subchunkIndexY * CHUNK_SIZE, chunkIndexZ * CHUNK_SIZE);
    aabbMax = aabbMin + glm::vec3(CHUNK_SIZE);
}

Subchunk::~Subchunk() = default;

void Subchunk::update() {
    
}

void Subchunk::setBlockId(int localX, int localY, int localZ, BlockId blockId) {
    if (!blockIds) blockIds = std::make_shared<SubchunkData>();
    blockIds->setBlockId(localX, localY, localZ, blockId);
}

BlockId Subchunk::getBlockId(int localX, int localY, int localZ) {
    if (!blockIds) return BlockId::Air;
    return blockIds->getBlockId(localX, localY, localZ);
}

} // namespace vox