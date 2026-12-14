#pragma once

#include "../buffer_deletion_queue.hpp"
#include "chunk.hpp"
#include "../vox_frame_info.hpp"

#include <unordered_map>

namespace vox {

// The number of chunks in the vertical direction of the world
constexpr int WORLD_HEIGHT_IN_CHUNKS = 16;

class World {
public:
    World(VoxDevice& device, VoxTexture& textureAtlas, BufferDeletionQueue& bufferDeletionQueue);
    ~World();

    // Delete copy constructor and copy assignment operator to prevent copying
    World(const World&) = delete;
    World& operator=(const World&) = delete;

    void update(FrameInfo &frameInfo, glm::vec3 playerPosition);

    // Getters and setters
    // Gets the block ID at the specified world coordinates
    // @param x The X coordinate in the world
    // @param y The Y coordinate in the world
    // @param z The Z coordinate in the world
    // @returns The BlockId at the specified coordinates, or BlockId::Air if out of bounds
    BlockId getBlockId(int x, int y, int z);
    // Sets the block ID at the specified world coordinates
    // @param x The X coordinate in the world
    // @param y The Y coordinate in the world
    // @param z The Z coordinate in the world
    // @param blockId The BlockId to set at the specified coordinates
    void setBlockId(int x, int y, int z, BlockId blockId);
    std::unordered_map<uint64_t, std::unique_ptr<Chunk>>& getLoadedChunks() { return loadedChunks; }

private:
    /**
    * Packs given chunk indices into a uint64
    * @precondition: i, and k must be between -2,147,483,648 to 2,147,483,647 (32 bits)
    */
    static uint64_t packChunkIndex (int32_t i, int32_t k);
    void pregenerateChunks();
    void unloadChunksOutsideRenderDistance(uint32_t currentFrame);
    void loadChunksInRenderDistance();
    void generateTerrainForEmptyChunks(bool shouldGenerateAll = false);
    void generateMeshesForChunksThatNeedIt();
    void uploadMeshesForChunksThatNeedIt(FrameInfo &frameInfo);
    // void spawnMobs();
    // void updateEntitysContainingChunk(Entity entity);

    VoxDevice& device;
    VoxTexture& textureAtlas;
    // Maps chunk positions to their corresponding chunks
    // Chunk positions are packed into a 64-bit integer key
    std::unordered_map<uint64_t, std::unique_ptr<Chunk>> loadedChunks;
    BufferDeletionQueue& bufferDeletionQueue;
    // Terrain generator for procedural world generation
    // std::unique_ptr<TerrainGenerator> terrainGenerator;
    int chunkRenderDistance = 5;
    float chunkGenerationDelay = 0.0f;
    float lastChunkGenerationTime = 0.0f;

    bool shouldLoadFollowPlayer = true;
    glm::vec3 currentLoadPosition{0.0f, 0.0f, 0.0f};

    // bool shouldShowChunkBoundaries;

    // std::unique_ptr<DataStore> dataStore;

    // Mob spawning parameters
    // int mobCapacity;
    // float lastMobSpawnTime;
    // float mobSpawnDelay;
};


/**
 * Converts the given world coordinates to the cooresponding block index
 * Example: position(17.5, 32.453, 20.3444) is block(17, 32, 20)
 * @param {*} worldX
 * @param {*} worldY
 * @param {*} worldZ
 * @returns
 */
static inline std::array<int32_t, 3> convertWorldPosToBlockIndex (float worldX, float worldY, float worldZ)
{
    float blockWidth = 1.0f;
    int32_t blockIndexX = static_cast<int32_t>(std::floor (worldX / blockWidth));
    int32_t blockIndexY = static_cast<int32_t>(std::floor (worldY / blockWidth));
    int32_t blockIndexZ = static_cast<int32_t>(std::floor (worldZ / blockWidth));
    return {blockIndexX, blockIndexY, blockIndexZ};
}

//========================================================================

// converts the given world coordinates to the containing chunk's
// chunk index
// Example: position(17, 32, 20) is in chunk(1, 0, 1)
// Chunks span the full height of the world so the Y value
// does not mean anything
static inline std::array<int32_t, 3> convertWorldPosToChunkIndex (float worldX, float worldY, float worldZ)
{
    float blockWidth = 1.0f;
    int32_t chunkIndexX = static_cast<int32_t>(std::floor (worldX / (SUBCHUNK_SIZE * blockWidth)));
    int32_t chunkIndexY = static_cast<int32_t>(std::floor (worldY / (CHUNK_HEIGHT  * blockWidth)));
    int32_t chunkIndexZ = static_cast<int32_t>(std::floor (worldZ / (SUBCHUNK_SIZE * blockWidth)));
    return {chunkIndexX, chunkIndexY, chunkIndexZ};
}

//========================================================================

// Converts the given block position to block index relative to the
// containing chunk.
static inline std::array<int32_t, 3> convertBlockToChunkBlockIndex (int32_t x, int32_t y, int32_t z)
{
    int32_t chunkBlockX = x < 0 ? (x + 1) % SUBCHUNK_SIZE + (SUBCHUNK_SIZE - 1) : x % SUBCHUNK_SIZE;
    int32_t chunkBlockY = y < 0 ? (y + 1) % CHUNK_HEIGHT  + (CHUNK_HEIGHT  - 1) : y % CHUNK_HEIGHT;
    int32_t chunkBlockZ = z < 0 ? (z + 1) % SUBCHUNK_SIZE + (SUBCHUNK_SIZE - 1) : z % SUBCHUNK_SIZE;
    return {chunkBlockX, chunkBlockY, chunkBlockZ};
}

//========================================================================

/**
 * Converts the given world position to the containing chunk block index
 * @param {Number} x
 * @param {Number} y
 * @param {Number} z
 */
static inline std::array<int32_t, 3> convertWorldToChunkBlockIndex (float x, float y, float z)
{
    auto blockIndex = convertWorldPosToBlockIndex (x, y, z);
    return convertBlockToChunkBlockIndex (blockIndex[0], blockIndex[1], blockIndex[2]);
}


} // namespace vox