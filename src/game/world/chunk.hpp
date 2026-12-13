#pragma once

#include "../buffer_deletion_queue.hpp"
#include "subchunk.hpp"
#include <array>


namespace vox {

// Forward declaration of the World class to avoid circular dependency
class World;

constexpr int SUBCHUNKS_PER_CHUNK = 16;
constexpr int CHUNK_HEIGHT = SUBCHUNKS_PER_CHUNK * SUBCHUNK_SIZE;

class Chunk {
public:
    Chunk(VoxDevice &device, World& world, int chunkIndexX, int chunkIndexZ, VoxTexture& textureAtlas, BufferDeletionQueue& bufferDeletionQueue);
    ~Chunk() = default;

    // Delete copy constructor and copy assignment operator to prevent copying of Chunk instances
    Chunk(const Chunk &) = delete;
    Chunk &operator=(const Chunk &) = delete;

    void initializeSubchunks();
    void generateMeshes();
    void disposeMeshes(uint32_t currentFrame);
    void update();

    // Getters and setters
    int getIndexX() const { return chunkIndexX; }
    int getIndexZ() const { return chunkIndexZ; }
    bool needsTerrainGeneration() const { return needsTerrainGeneration_; }
    bool needsMeshGeneration() const { return needsMeshGeneration_; }
    void setNeedsTerrainGeneration(bool needsTerrainGeneration) { needsTerrainGeneration_ = needsTerrainGeneration; }
    void setNeedsMeshGeneration(bool needsMeshGeneration) { needsMeshGeneration_ = needsMeshGeneration; }
    BlockId getBlockId(int localX, int localY, int localZ);
    void setBlockId(int localX, int localY, int localZ, BlockId blockId);
    const std::array<std::unique_ptr<Subchunk>, SUBCHUNKS_PER_CHUNK>& getSubchunks() const { return subchunks; }

private:
    VoxDevice &device;
    // Save a reference to the world this chunk belongs to
    // This allows the chunk to access neighboring chunks and world data as needed
    World& world;
    VoxTexture& textureAtlas;
    BufferDeletionQueue& bufferDeletionQueue;
    int chunkIndexX;
    int chunkIndexZ;
    // Terrain generation
    bool needsTerrainGeneration_ = true;
    bool needsMeshGeneration_ = true;
    std::array<std::unique_ptr<Subchunk>, SUBCHUNKS_PER_CHUNK> subchunks;
};

} // namespace vox