#pragma once

#include "subchunk.hpp"
#include <array>

namespace vox {

constexpr int SUBCHUNKS_PER_CHUNK = 16;

class Chunk {
public:
    Chunk(VoxDevice &device, int chunkIndexX, int chunkIndexZ, VoxTexture& textureAtlas);
    ~Chunk() = default;

    // Delete copy constructor and copy assignment operator to prevent copying of Chunk instances
    Chunk(const Chunk &) = delete;
    Chunk &operator=(const Chunk &) = delete;

    void initializeSubchunks();
    void generateMeshes();
    void update();

    // Getters and setters
    int getIndexX() const { return chunkIndexX; }
    int getIndexZ() const { return chunkIndexZ; }
    bool needsTerrainGeneration() const { return needsTerrainGeneration_; }
    bool needsMeshGeneration() const { return needsMeshGeneration_; }
    void setNeedsTerrainGeneration(bool needsTerrainGeneration) { needsTerrainGeneration_ = needsTerrainGeneration; }
    void setNeedsMeshGeneration(bool needsMeshGeneration) { needsMeshGeneration_ = needsMeshGeneration; }
    void setBlockId(int localX, int localY, int localZ, BlockId blockId);
    BlockId getBlockId(int localX, int localY, int localZ);
    const std::array<std::unique_ptr<Subchunk>, SUBCHUNKS_PER_CHUNK>& getSubchunks() const { return subchunks; }

private:
    VoxDevice &device;
    VoxTexture& textureAtlas;
    int chunkIndexX;
    int chunkIndexZ;
    // Terrain generation
    bool needsTerrainGeneration_ = true;
    bool needsMeshGeneration_ = true;
    std::array<std::unique_ptr<Subchunk>, SUBCHUNKS_PER_CHUNK> subchunks;
};

} // namespace vox