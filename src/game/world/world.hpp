#pragma once

#include "../buffer_deletion_queue.hpp"
#include "chunk.hpp"
#include "../frame_info.hpp"
#include "../utils/thread_safe_queue.hpp"
#include "../utils/worker_pool.hpp"
#include "terrain_generation.hpp"
#include "../../engine/vox_buffer_arena.hpp"

#include <unordered_map>

namespace vox {

// The number of chunks in the vertical direction of the world
constexpr int WORLD_HEIGHT_IN_CHUNKS = 16;

class World {
public:
    World(VoxDevice& device, VoxTexture& textureAtlas, BufferDeletionQueue& bufferDeletionQueue, uint32_t maxFramesInFlight);
    ~World();

    // Delete copy constructor and copy assignment operator to prevent copying
    World(const World&) = delete;
    World& operator=(const World&) = delete;

    void update(FrameInfo &frameInfo, glm::vec3 playerPosition);
    void addToReadyList(Subchunk* subchunk);
    void removeFromReadyList(Subchunk* subchunk);
    void flushBufferArenas(uint32_t currentFrame);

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
    std::vector<Subchunk*>& getSubchunksToDraw() { return visibleSubchunks; }
    VoxBufferArena* getSolidVertexBufferArena() { return solidVertexBufferArena.get(); }
    VoxBufferArena* getWaterVertexBufferArena() { return waterVertexBufferArena.get(); }
    VoxBufferArena* getSharedIndexBufferArena() { return sharedIndexBufferArena.get(); }

private:
    /**
    * Packs given chunk indices into a uint64
    * @precondition: i, and k must be between -2,147,483,648 to 2,147,483,647 (32 bits)
    */
    static uint64_t packChunkIndex (int32_t i, int32_t k);
    void pregenerateChunks();
    void queueChunksToUnload(FrameInfo &frameInfo);
    void unloadQueuedChunks(FrameInfo &frameInfo);
    void loadChunksInRenderDistance();
    void generateTerrainForEmptyChunks(bool shouldGenerateAll = false);
    void queueTerrainGenJobs(FrameInfo &frameInfo);
    void applyTerrainGenResults();
    void generateMeshesForChunksThatNeedIt();
    void queueMeshGenJobs(FrameInfo& frameInfo);
    void applyMeshGenResults();
    void uploadMeshesForChunksThatNeedIt(FrameInfo &frameInfo);
    void createVertexBufferForSolidBlocks(Subchunk* subchunk, FrameInfo &frameInfo);
    void createIndexBufferForSolidBlocks(Subchunk* subchunk, FrameInfo &frameInfo);
    void createVertexBufferForWater(Subchunk* subchunk, FrameInfo &frameInfo);
    void createIndexBufferForWater(Subchunk* subchunk, FrameInfo &frameInfo);
    void frustumCullSubchunks(FrameInfo &frameInfo);
    // void spawnMobs();
    // void updateEntitysContainingChunk(Entity entity);

    VoxDevice& device;
    VoxTexture& textureAtlas;
    // Maps chunk positions to their corresponding chunks
    // Chunk positions are packed into a 64-bit integer key
    std::unordered_map<uint64_t, std::unique_ptr<Chunk>> loadedChunks;
    // Subchunks that need to be unloaded
    std::vector<glm::ivec2> chunksToUnload;
    // Maximum time budget (in milliseconds) for unloading chunks per frame
    static constexpr double unloadBudgetMs = 1.0;
    // Subchunks that need to be meshed in the current frame
    // This is used to avoid needing to search through all subchunks to find which ones need meshing
    std::vector<glm::ivec3> subchunksToMesh;
    // Subchunks that need to be uploaded in the current frame
    // This is used to avoid needing to search through all subchunks to find which ones need uploading
    std::vector<glm::ivec3> subchunksToUpload;
    // Temp local buffer (allocated as a member viable to avoid alloc during frame updates)
    std::vector<glm::ivec3> subchunksStillWaiting;
    // Subchunks that have meshes ready to be drawn
    // This is faster to iterate through than the unordered_map which contains empty subchunks
    std::vector<Subchunk*> subchunksWithReadyMeshes;
    // Subchunks that are visible in the current frame after frustum culling
    std::vector<Subchunk*> visibleSubchunks;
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

    // Device mesh arenas
    uint32_t maxFramesInFlight;
    VkDeviceSize solidVertexBufferArenaSize = 512 * 1024 * 1024; // 512 MiB
    VkDeviceSize waterVertexBufferArenaSize = 256 * 1024 * 1024; // 256 MiB
    VkDeviceSize sharedIndexBufferArenaSize = 256 * 1024 * 1024; // 256 MiB
    std::unique_ptr<VoxBufferArena> solidVertexBufferArena;
    std::unique_ptr<VoxBufferArena> waterVertexBufferArena;
    std::unique_ptr<VoxBufferArena> sharedIndexBufferArena;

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