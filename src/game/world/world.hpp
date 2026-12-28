#pragma once

#include "../buffer_deletion_queue.hpp"
#include "chunk.hpp"
#include "../frame_info.hpp"
#include "../utils/thread_safe_queue.hpp"
#include "../utils/worker_pool.hpp"
#include "terrain_generation.hpp"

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
    void addToDrawList(Subchunk* subchunk);
    void removeFromDrawList(Subchunk* subchunk);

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
    std::vector<Subchunk*>& getSubchunksToDraw() { return subchunksToDraw; }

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
    void queueTerrainGenJobs();
    void applyTerrainGenResults();
    void generateMeshesForChunksThatNeedIt();
    void queueMeshGenJobs();
    void applyMeshGenResults();
    void uploadMeshesForChunksThatNeedIt(FrameInfo &frameInfo);
    // void spawnMobs();
    // void updateEntitysContainingChunk(Entity entity);

    VoxDevice& device;
    VoxTexture& textureAtlas;
    // Maps chunk positions to their corresponding chunks
    // Chunk positions are packed into a 64-bit integer key
    std::unordered_map<uint64_t, std::unique_ptr<Chunk>> loadedChunks;
    // Subchunks that need to be meshed in the current frame
    // This is used to avoid needing to search through all subchunks to find which ones need meshing
    std::vector<glm::ivec3> subchunksToMesh;
    // Subchunks that need to be uploaded in the current frame
    // This is used to avoid needing to search through all subchunks to find which ones need uploading
    std::vector<glm::ivec3> subchunksToUpload;
    // Temp local buffer (allocated as a member viable to avoid alloc during frame updates)
    std::vector<glm::ivec3> subchunksStillWaiting;
    // Subchunks that need to be drawn in the current frame
    // This is faster to iterate through than the unordered_map which contains empty subchunks
    std::vector<Subchunk*> subchunksToDraw;
    BufferDeletionQueue& bufferDeletionQueue;

    // Terrain generation
    std::unique_ptr<TerrainGenerator> terrainGenerator;
    int pregenChunkDistance = 1;
    // The distance (in chunks) to pre-generate around the player before normal rendering
    // chunks = (2r + 1) * (2r + 1) in the XZ plane
    int chunkRenderDistance = 25;
    float chunkGenerationDelay = 0.0f;
    float lastChunkGenerationTime = 0.0f;
    bool shouldLoadFollowPlayer = true;
    glm::vec3 currentLoadPosition{0.0f, 0.0f, 0.0f};
    ThreadSafeQueue<TerrainGenerationResultData> terrainGenerationResultQueue;

    // Meshing
    ThreadSafeQueue<MeshGenerationResult> meshGenerationResultQueue;

    // bool shouldShowChunkBoundaries;

    // std::unique_ptr<DataStore> dataStore;

    // Mob spawning parameters
    // int mobCapacity;
    // float lastMobSpawnTime;
    // float mobSpawnDelay;

    // Worker pool for offloading world generation tasks
    // Note: must be destroyed before result queues (defined after result queues)
    WorkerPool workerPool;
};

} // namespace vox