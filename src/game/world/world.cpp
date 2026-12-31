#include "world.hpp"

#include "chunk.hpp"
#include "mesh_generation.hpp"
#include "terrain_generation.hpp"
#include "../utils/timer.hpp"

#include <chrono>
#include <iostream>
#include <print>

namespace vox {

World::World(VoxDevice& device, VoxTexture& textureAtlas, BufferDeletionQueue& bufferDeletionQueue, uint32_t maxFramesInFlight)
    : device(device),
      textureAtlas(textureAtlas),
      bufferDeletionQueue(bufferDeletionQueue),
      workerPool(std::thread::hardware_concurrency() - 1),
      maxFramesInFlight(maxFramesInFlight) {
    terrainGenerator = std::make_unique<TerrainGenerator>();

    // Initialize buffer arenas for mesh data
    solidVertexBufferArena = std::make_unique<VoxBufferArena>(
        device,
        solidVertexBufferArenaSize,
        sizeof(SubchunkVertex),
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        maxFramesInFlight
    );
    waterVertexBufferArena = std::make_unique<VoxBufferArena>(
        device,
        waterVertexBufferArenaSize,
        sizeof(SubchunkWaterVertex),
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        maxFramesInFlight
    );
    sharedIndexBufferArena = std::make_unique<VoxBufferArena>(
        device,
        sharedIndexBufferArenaSize,
        sizeof(uint32_t),
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        maxFramesInFlight
    );

    pregenerateChunks();
}

World::~World() {}

void World::update(FrameInfo &frameInfo, glm::vec3 playerPosition) {
    if (shouldLoadFollowPlayer)
        currentLoadPosition = playerPosition;

    Timer updateTimer;
    updateTimer.start();
    // Unload chunks that are outside the render distance
    auto unloadStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    unloadChunksOutsideRenderDistance (frameInfo.frameIndex);
    auto unloadEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds

    // Load chunks that are within the render distance
    auto loadStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    loadChunksInRenderDistance ();
    auto loadEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds

    // Generate terrain for chunks that need it (queue as terrain generation jobs)
    auto terrainStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    queueTerrainGenJobs ();
    auto terrainEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds

    // Process terrain generation results
    auto terrainResultStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    applyTerrainGenResults();
    auto terrainResultEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds

    // Update the meshes of any chunk (queue as a mesh generation job)
    auto meshStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    Timer meshTimer;
    meshTimer.start();
    queueMeshGenJobs ();
    meshTimer.stop();
    auto meshEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    frameInfo.frameProfiler.record(ProfileStage::WorldMeshQueue, meshTimer.getMilliseconds());

    // Process mesh generation results
    auto meshResultStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    applyMeshGenResults();
    auto meshResultEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds

    // Upload the mesh data to the GPU for any chunk that has a new mesh
    Timer uploadTimer;
    uploadTimer.start();
    auto uploadStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    uploadMeshesForChunksThatNeedIt (frameInfo);
    uploadTimer.stop();
    auto uploadEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    frameInfo.frameProfiler.record(ProfileStage::WorldMeshUpload, uploadTimer.getMilliseconds());

    // Perform frustum culling for subchunks
    Timer frustumCullingTimer;
    frustumCullingTimer.start();
    auto frustumCullingStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    frustumCullSubchunks(frameInfo);
    frustumCullingTimer.stop();
    auto frustumCullingEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    frameInfo.frameProfiler.record(ProfileStage::WorldFrustumCulling, frustumCullingTimer.getMilliseconds());

    // this.spawnMobs ();
    
    for (const auto& [key, chunk] : loadedChunks)
        chunk->update ();

    // Update entities
    // for (const auto& entity : getEntities ())
    // {
    //     entity.update (deltaTime);
    //     updateEntitysContainingChunk (entity);
    // }

    updateTimer.stop();
    auto updateTimeMs = updateTimer.getMilliseconds();
    frameInfo.frameProfiler.record(ProfileStage::WorldUpdate,updateTimeMs);
    const int reportThresholdMs = 5;
    if (updateTimeMs > reportThresholdMs)
        std::cout << "World update took " << updateTimeMs << " ms"
            << " (Unload: " << (unloadEndTimeMs - unloadStartTimeMs) << " ms, Load: "
            << (loadEndTimeMs - loadStartTimeMs) << " ms, Queue Terrain: "
            << (terrainEndTimeMs - terrainStartTimeMs) << " ms, Apply Terrain: "
            << (terrainResultEndTimeMs - terrainResultStartTimeMs) << " ms, Mesh: "
            << (meshEndTimeMs - meshStartTimeMs) << " ms, Mesh Result: "
            << (meshResultEndTimeMs - meshResultStartTimeMs) << " ms, Upload: "
            << (uploadEndTimeMs - uploadStartTimeMs) << " ms, (Uploads: "
            << (MAX_BUFFER_UPLOADS_PER_FRAME - frameInfo.bufferUploadsLeftForFrame) << "))" << std::endl;
}

void World::addToReadyList(Subchunk* subchunk) {
    size_t index = subchunksWithReadyMeshes.size();
    subchunksWithReadyMeshes.push_back(subchunk);
    subchunk->drawListIndex = index;
}

void World::removeFromReadyList(Subchunk* subchunk) {
    size_t index = subchunk->drawListIndex;
    // Ensure the subchunk is actually in the draw list before attempting to remove it
    if (index == INVALID || index >= subchunksWithReadyMeshes.size())
        return;

    // Swap with the last element in the draw list to maintain a contiguous array
    // This avoids a O(n) shift operation
    subchunksWithReadyMeshes[index] = subchunksWithReadyMeshes.back();
    subchunksWithReadyMeshes[index]->drawListIndex = index;
    subchunksWithReadyMeshes.pop_back();
    subchunk->drawListIndex = INVALID;
}

void World::flushBufferArenas(uint32_t currentFrame) {
    solidVertexBufferArena->flushFrees(currentFrame);
    waterVertexBufferArena->flushFrees(currentFrame);
    sharedIndexBufferArena->flushFrees(currentFrame);
}

BlockId World::getBlockId(int x, int y, int z) {
    auto chunkIndices = convertWorldPosToChunkIndex(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
    uint64_t key = packChunkIndex(chunkIndices[0], chunkIndices[2]);
    if (loadedChunks.contains(key)) {
        auto& chunk = loadedChunks[key];
        auto chunkBlockIndices = convertBlockToChunkBlockIndex(x, y, z);
        return chunk->getBlockId(chunkBlockIndices[0], chunkBlockIndices[1], chunkBlockIndices[2]);
    }
    return BlockId::Air; // Return Air if the chunk is not loaded
}

void World::setBlockId(int x, int y, int z, BlockId blockId) {
    auto chunkIndices = convertWorldPosToChunkIndex(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
    uint64_t key = packChunkIndex(chunkIndices[0], chunkIndices[2]);
    if (loadedChunks.contains(key)) {
        auto& chunk = loadedChunks[key];
        auto chunkBlockIndices = convertBlockToChunkBlockIndex(x, y, z);
        chunk->setBlockId(chunkBlockIndices[0], chunkBlockIndices[1], chunkBlockIndices[2], blockId);
    }
} 

// ================================================================================================
// PRIVATE METHOD IMPLEMENTATIONS

uint64_t World::packChunkIndex (int32_t i, int32_t k) {
    uint64_t unsignedi = static_cast<uint64_t>(i) & 0xFFFFFFFF;
    uint64_t unsignedk = static_cast<uint64_t>(k) & 0xFFFFFFFF;
    return (unsignedi << 32) | unsignedk;
}

void World::pregenerateChunks () {
    std::cout << "Pre-generating World..." << std::endl;
    Timer timer;
    timer.start();

    // Switch to pre-generate render distance
    int chunkRenderDistance_ = chunkRenderDistance;
    chunkRenderDistance = pregenChunkDistance;

    // Unload chunks that are outside the render distance
    Timer timerUnload;
    timerUnload.start();
    unloadChunksOutsideRenderDistance (0);
    timerUnload.stop();

    // Load chunks that are within the render distance
    Timer timerLoad;
    timerLoad.start();
    loadChunksInRenderDistance ();
    timerLoad.stop();

    // Generate terrain for all empty loaded chunks
    // FIXME: Use worker pool to generate terrain asynchronously and in parallel
    Timer timerGenerate;
    timerGenerate.start();
    generateTerrainForEmptyChunks (true);
    timerGenerate.stop();

    // Update the meshes of any chunk that changed
    // FIXME: Use worker pool to generate meshes asynchronously and in parallel
    Timer timerMesh;
    timerMesh.start();
    generateMeshesForChunksThatNeedIt ();
    timerMesh.stop();

    // FIXME: We need frameinfo but that doesnt exist at this point
    // uploadMeshesForChunksThatNeedIt ();

    std::cout << "Finished pre-generating world" << std::endl;
    timer.stop();
    std::cout << "Pre-generation took " << timer.getMilliseconds() << " ms" << std::endl;
    std::println("   {:<16} {:>10} {:>8}", "Stage", "Time (ms)", "% Total");
    std::println("   {:<16} {:>10.3f} {:>8.2f}", "Unload", timerUnload.getMilliseconds(), (timerUnload.getMilliseconds() / timer.getMilliseconds()) * 100);
    std::println("   {:<16} {:>10.3f} {:>8.2f}", "Load", timerLoad.getMilliseconds(), (timerLoad.getMilliseconds() / timer.getMilliseconds()) * 100);
    std::println("   {:<16} {:>10.3f} {:>8.2f}", "Generate", timerGenerate.getMilliseconds(), (timerGenerate.getMilliseconds() / timer.getMilliseconds()) * 100);
    std::println("   {:<16} {:>10.3f} {:>8.2f}", "Mesh", timerMesh.getMilliseconds(), (timerMesh.getMilliseconds() / timer.getMilliseconds()) * 100);
    std::println("   {:<16} {:>10.3f} {:>8.2f}", "Total", timer.getMilliseconds(), 100.0);

    // Restore the original render distance
    chunkRenderDistance = chunkRenderDistance_;
}

void World::unloadChunksOutsideRenderDistance (uint32_t currentFrame)
{
    auto currentCentralChunkIndices = convertWorldPosToChunkIndex (
        currentLoadPosition.x,
        currentLoadPosition.y,
        currentLoadPosition.z
    );
    // loading 1 chunk further than render distance
    // so that chunk meshes blend
    int loadDistance = chunkRenderDistance + 1;
    int chunkLowerBoundX = currentCentralChunkIndices[0] - loadDistance;
    int chunkUpperBoundX = currentCentralChunkIndices[0] + loadDistance;
    int chunkLowerBoundZ = currentCentralChunkIndices[2] - loadDistance;
    int chunkUpperBoundZ = currentCentralChunkIndices[2] + loadDistance;
    // Unload chunks that are outside the render distance
    // Use iterator so we can safely erase elements while iterating
    for (auto it = loadedChunks.begin(); it != loadedChunks.end(); )
    {
        auto key = it->first;
        auto& chunk = it->second;
        // Ensure chunk is not within the render distance XZ plane
        int chunkIndexX = chunk->getIndexX();
        int chunkIndexZ = chunk->getIndexZ();
        bool isWithinBoundsX = chunkLowerBoundX <= chunkIndexX &&
            chunkIndexX <= chunkUpperBoundX;
        bool isWithinBoundsZ = chunkLowerBoundZ <= chunkIndexZ &&
            chunkIndexZ <= chunkUpperBoundZ;
        if (isWithinBoundsX && isWithinBoundsZ) {
            ++it;
            continue;
        }
        // This chunk is not within the bounds, so lets remove it
        
        if constexpr (debugEnabled) {
            std::cout << "Unloading chunk '" << chunkIndexX << ", " << chunkIndexZ << "'" << std::endl;
        }

        // Ensure the subchunks are removed from the draw list
        for (auto& subchunk : chunk->getSubchunks()) {
            if (subchunk != nullptr) 
                removeFromReadyList(subchunk.get());
        }
        
        // Dispose of the chunk's meshes to free GPU resources
        // FIXME: Move this to a function
        for (auto &subchunk : chunk->getSubchunks()) {
            if (subchunk) {
                auto& deviceData = subchunk->getMeshDeviceData();
                // Dispose of the subchunk's meshes to free GPU resources
                // Add to the deletion queue so these will be properly disposed of when it is safe to do so.
                if (deviceData.solid.indexCount > 0) {
                    solidVertexBufferArena->deferFree(deviceData.solid.vertexSlice, currentFrame);
                    sharedIndexBufferArena->deferFree(deviceData.solid.indexSlice, currentFrame);
                }
                if (deviceData.water.indexCount > 0) {
                    waterVertexBufferArena->deferFree(deviceData.water.vertexSlice, currentFrame);
                    sharedIndexBufferArena->deferFree(deviceData.water.indexSlice, currentFrame);
                }

                // All buffers scheduled for deletion, so we can safely reset the counts
                deviceData.solid.vertexSlice = {};
                deviceData.solid.indexSlice = {};
                deviceData.water.vertexSlice = {};
                deviceData.water.indexSlice = {};
            }
        }

        it = loadedChunks.erase (it);
        // store chunk's entities so they can be reloaded
        // NOTE: We may want to only store certain entities
        // Minecraft typically only saves mobs that the player interacted with
        // ItemEntities should always be stored though.
        // const bool hasEntitiesToStore = chunk.entities.length > 0;
        // const bool hadPreviouslyStoredEntities = dataStore.getEntities (chunkIndexX, chunkIndexZ) != nullptr;
        // if (hasEntitiesToStore || hadPreviouslyStoredEntities)
        // {
        //     std::cout << "Storing " << chunk.entities.length << " entities for chunk '" << key << "'" << std::endl;
        //     dataStore.setEntities (chunkIndexX, chunkIndexZ, chunk.entities);
        // }
        // // Remove entities from the world
        // for (const auto& entity : chunk.entities)
        // {
        //     entity.removeFromParent ();
        // }
        // chunk.disposeInstances ();
    }
}

void World::loadChunksInRenderDistance () {
    auto currentCentralChunkIndices = convertWorldPosToChunkIndex (
        currentLoadPosition.x,
        currentLoadPosition.y,
        currentLoadPosition.z
    );
    // loading 1 chunk further than render distance so that chunk meshes blend
    int loadDistance = chunkRenderDistance + 1;
    // int loadDistance = chunkRenderDistance;
    int chunkLowerBoundX = currentCentralChunkIndices[0] - loadDistance;
    int chunkUpperBoundX = currentCentralChunkIndices[0] + loadDistance;
    int chunkLowerBoundZ = currentCentralChunkIndices[2] - loadDistance;
    int chunkUpperBoundZ = currentCentralChunkIndices[2] + loadDistance;
    for (int x = chunkLowerBoundX; x <= chunkUpperBoundX; ++x) {
        for (int z = chunkLowerBoundZ; z <= chunkUpperBoundZ; ++z) {
            uint64_t key = packChunkIndex(x, z);
            // Ensure chunk wasnt already loaded
            if (loadedChunks.contains(key))
                continue;

            if constexpr (debugEnabled) {
                std::cout << "Loading new chunk '" << x << ", " << z << "'" << std::endl;
            }

            // chunk was not previously loaded, need to create a new chunk
            loadedChunks.try_emplace(key, std::make_unique<Chunk>(x, z));
        }
    }
}

void World::generateTerrainForEmptyChunks (bool shouldGenerateAll)
{
    for (auto& [key, chunk] : loadedChunks)
    {
        // Ensure chunk needs terrain generation
        if (chunk->getState() != ChunkState::Empty)
            continue;

        chunk->setState(ChunkState::TerrainQueued);

        if constexpr (debugEnabled) {
            std::cout << "Generating terrain for chunk '" << chunk->getIndexX() << ", " << chunk->getIndexZ() << "'" << std::endl;
        }

        auto chunkData = terrainGenerator->generateTerrain(chunk->getIndexX() * CHUNK_SIZE, chunk->getIndexZ() * CHUNK_SIZE);
        for (int subchunkIndex = 0; subchunkIndex < SUBCHUNKS_PER_CHUNK; ++subchunkIndex) {
            if (chunk->subchunks[subchunkIndex]) {
                chunk->subchunks[subchunkIndex]->blockIds = chunkData->subchunkDatas[subchunkIndex];
            }
        }

        chunk->setState(ChunkState::Ready);
        
        // Chunk is now ready for meshing
        // Add all subchunks of this chunk to the list of subchunks to mesh
        for (int subchunkIndex = 0; subchunkIndex < SUBCHUNKS_PER_CHUNK; ++subchunkIndex) {
            if (chunk->subchunks[subchunkIndex]) {
                subchunksToMesh.push_back(glm::ivec3(chunk->getIndexX(), subchunkIndex, chunk->getIndexZ()));
            }
        }
    }
}

void World::queueTerrainGenJobs()
{
    for (auto& [key, chunk] : loadedChunks)
    {
        // Ensure chunk needs terrain generation
        if (chunk->getState() != ChunkState::Empty)
            continue;

        if constexpr (debugEnabled) {
            std::cout << "Queuing terrain gen job for chunk '" << chunk->getIndexX() << ", " << chunk->getIndexZ() << "'" << std::endl;
        }

        const int32_t chunkIndexX = chunk->getIndexX();
        const int32_t chunkIndexZ = chunk->getIndexZ();
        workerPool.enqueue([this, chunkIndexX, chunkIndexZ]() {
            auto chunkData = terrainGenerator->generateTerrain(chunkIndexX * CHUNK_SIZE, chunkIndexZ * CHUNK_SIZE);
            terrainGenerationResultQueue.push({chunkIndexX, chunkIndexZ, std::move(chunkData)});
        });

        chunk->setState(ChunkState::TerrainQueued);
    }
}

void World::applyTerrainGenResults()
{
    // Grab all finished terrain generation jobs
    auto terrainJobResults = terrainGenerationResultQueue.drain();
    // Populate the actual chunks with the generated terrain data
    while (!terrainJobResults.empty()) {
        auto result = std::move(terrainJobResults.front());
        terrainJobResults.pop();

        uint64_t key = packChunkIndex(result.chunkIndexX, result.chunkIndexZ);
        auto chunkIt = loadedChunks.find(key);
        // Ensure the chunk exists before attempting to populate it with terrain data
        // This may happen if the chunk was unloaded before the terrainGen job finished
        if (chunkIt == loadedChunks.end())
            continue;

        if constexpr (debugEnabled) {
            std::cout << "Processing terrain generation result for chunk '" << result.chunkIndexX << ", " << result.chunkIndexZ << "'" << std::endl;
        }

        auto& chunk = chunkIt->second;
        for (int subchunkIndex = 0; subchunkIndex < SUBCHUNKS_PER_CHUNK; ++subchunkIndex) {
            if (chunk->subchunks[subchunkIndex]) {
                chunk->subchunks[subchunkIndex]->blockIds = std::move(result.chunkData->subchunkDatas[subchunkIndex]);
            }
        }
        chunk->setState(ChunkState::Ready);

        // Chunk is now ready for meshing
        // Add all subchunks of this chunk to the list of subchunks to mesh
        for (int subchunkIndex = 0; subchunkIndex < SUBCHUNKS_PER_CHUNK; ++subchunkIndex) {
            if (chunk->subchunks[subchunkIndex]) {
                subchunksToMesh.push_back(glm::ivec3(result.chunkIndexX, subchunkIndex, result.chunkIndexZ));
            }
        }
    }
}

// FIXME: Remove this in favor of the worker pool mesh generation
void World::generateMeshesForChunksThatNeedIt () {
    subchunksStillWaiting.clear();
    subchunksStillWaiting.reserve(subchunksToMesh.size());
    for (auto key : subchunksToMesh) {
        int32_t x = key.x;
        int32_t z = key.z;
        uint64_t packedKey = packChunkIndex(x, z);
        auto chunkIt = loadedChunks.find (packedKey);

        // Ensure chunk exists (skip if not loaded anymore)
        if (chunkIt == loadedChunks.end())
            continue;
        auto& chunk = chunkIt->second;

        // Ensure the chunk is still ready for mesh generation
        if (chunk->getState() != ChunkState::Ready)
            continue;

        auto &subchunk = chunk->getSubchunks()[key.y];
        // Ensure the subchunk exists and needs a mesh
        if (!subchunk || subchunk->getState() != SubchunkState::NoMesh || subchunk->blockIds == nullptr)
            continue;

        // Ensure that neighboring meshes have their terrain generated
        // This is needed so that we can eliminate unneeded faces at chunk boundaries
        // This can happen if neighboring chunks are still being generated (like in the case where we do one chunk per frame)
        auto northChunkIt = loadedChunks.find(packChunkIndex(chunk->getIndexX(), chunk->getIndexZ() - 1));
        bool isNorthGenerated = northChunkIt != loadedChunks.end() && northChunkIt->second->getState() == ChunkState::Ready;
        auto eastChunkIt = loadedChunks.find(packChunkIndex(chunk->getIndexX() + 1, chunk->getIndexZ()));
        bool isEastGenerated = eastChunkIt != loadedChunks.end() && eastChunkIt->second->getState() == ChunkState::Ready;
        auto southChunkIt = loadedChunks.find(packChunkIndex(chunk->getIndexX(), chunk->getIndexZ() + 1));
        bool isSouthGenerated = southChunkIt != loadedChunks.end() && southChunkIt->second->getState() == ChunkState::Ready;
        auto westChunkIt = loadedChunks.find(packChunkIndex(chunk->getIndexX() - 1, chunk->getIndexZ()));
        bool isWestGenerated = westChunkIt != loadedChunks.end() && westChunkIt->second->getState() == ChunkState::Ready;
        if (!isNorthGenerated
            || !isEastGenerated
            || !isSouthGenerated
            || !isWestGenerated) {
            if constexpr (debugEnabled) {
                std::cout << "Skipping mesh generation for chunk '" << chunk->getIndexX() << ", " << chunk->getIndexZ() << "' because neighboring chunks are not generated." << std::endl;
            }
            // Will need to revisit another frame when neighbors are generated
            subchunksStillWaiting.push_back({key.x, key.y, key.z});
            continue;
        }

        subchunk->setState(SubchunkState::MeshQueued);

        if constexpr (debugEnabled) {
            std::cout << "Generating meshes for subchunk '" << chunk->getIndexX() << ", " << key.y << ", " << chunk->getIndexZ() << "'" << std::endl;
        }

        // Generate the mesh for the subchunk
        SubchunkMeshGenerationData meshData;
        meshData.x = chunk->getIndexX() * CHUNK_SIZE;
        meshData.y = key.y * CHUNK_SIZE;
        meshData.z = chunk->getIndexZ() * CHUNK_SIZE;
        meshData.center = subchunk->blockIds;
        meshData.up = key.y == SUBCHUNKS_PER_CHUNK - 1 ? nullptr : chunk->getSubchunks()[key.y + 1]->blockIds;
        meshData.down = key.y == 0                     ? nullptr : chunk->getSubchunks()[key.y - 1]->blockIds;
        meshData.left = westChunkIt->second->getSubchunks()[key.y]->blockIds;
        meshData.right = eastChunkIt->second->getSubchunks()[key.y]->blockIds;
        meshData.front = southChunkIt->second->getSubchunks()[key.y]->blockIds;
        meshData.back = northChunkIt->second->getSubchunks()[key.y]->blockIds;
        subchunk->meshData = generateMesh(meshData);

        subchunk->setState(SubchunkState::MeshReadyNotUploaded);

        // Mark the subchunk as ready to be uploaded in the next frame
        subchunksToUpload.push_back({chunk->getIndexX(), key.y, chunk->getIndexZ()});
    }

    // Re-queue subchunks that are still waiting for neighbors
    subchunksToMesh.swap(subchunksStillWaiting);
}

void World::queueMeshGenJobs() {
    auto currentCentralChunkIndices = convertWorldPosToChunkIndex (
        currentLoadPosition.x,
        currentLoadPosition.y,
        currentLoadPosition.z
    );
    int loadDistance = chunkRenderDistance;
    int chunkLowerBoundX = currentCentralChunkIndices[0] - loadDistance;
    int chunkUpperBoundX = currentCentralChunkIndices[0] + loadDistance;
    int chunkLowerBoundZ = currentCentralChunkIndices[2] - loadDistance;
    int chunkUpperBoundZ = currentCentralChunkIndices[2] + loadDistance;
    subchunksStillWaiting.clear();
    subchunksStillWaiting.reserve(subchunksToMesh.size());
    for (auto key : subchunksToMesh) {
        int32_t x = key.x;
        int32_t z = key.z;
        uint64_t packedKey = packChunkIndex(x, z);
        auto chunkIt = loadedChunks.find (packedKey);

        // Ensure chunk exists (skip if not loaded anymore)
        if (chunkIt == loadedChunks.end())
            continue;
        auto& chunk = chunkIt->second;

        // Ensure chunk is within render distance
        // This check guards against loaded chunks outside of the render distance
        // This skips the expensive neighbor checks since we know the outer ring will not be rendered anyway
        int chunkIndexX = key.x;
        int chunkIndexZ = key.z;
        bool isWithinBoundsX = chunkLowerBoundX <= chunkIndexX &&
            chunkIndexX <= chunkUpperBoundX;
        bool isWithinBoundsZ = chunkLowerBoundZ <= chunkIndexZ &&
            chunkIndexZ <= chunkUpperBoundZ;
        if (!isWithinBoundsX || !isWithinBoundsZ) {
            subchunksStillWaiting.push_back(key);
            continue;
        }

        // Ensure the chunk is still ready for mesh generation
        if (chunk->getState() != ChunkState::Ready)
            continue;

        auto &subchunk = chunk->getSubchunks()[key.y];
        // Ensure the subchunk exists and needs a mesh
        if (!subchunk || subchunk->getState() != SubchunkState::NoMesh || subchunk->blockIds == nullptr)
            continue;

        // Ensure that neighboring meshes have their terrain generated
        // This is needed so that we can eliminate unneeded faces at chunk boundaries
        // This can happen if neighboring chunks are still being generated (like in the case where we do one chunk per frame)
        auto northChunkIt = loadedChunks.find(packChunkIndex(chunk->getIndexX(), chunk->getIndexZ() - 1));
        bool isNorthGenerated = northChunkIt != loadedChunks.end() && northChunkIt->second->getState() == ChunkState::Ready;
        auto eastChunkIt = loadedChunks.find(packChunkIndex(chunk->getIndexX() + 1, chunk->getIndexZ()));
        bool isEastGenerated = eastChunkIt != loadedChunks.end() && eastChunkIt->second->getState() == ChunkState::Ready;
        auto southChunkIt = loadedChunks.find(packChunkIndex(chunk->getIndexX(), chunk->getIndexZ() + 1));
        bool isSouthGenerated = southChunkIt != loadedChunks.end() && southChunkIt->second->getState() == ChunkState::Ready;
        auto westChunkIt = loadedChunks.find(packChunkIndex(chunk->getIndexX() - 1, chunk->getIndexZ()));
        bool isWestGenerated = westChunkIt != loadedChunks.end() && westChunkIt->second->getState() == ChunkState::Ready;
        if (!isNorthGenerated
            || !isEastGenerated
            || !isSouthGenerated
            || !isWestGenerated) {
            if constexpr (debugEnabled) {
                std::cout << "Skipping mesh generation for chunk '" << chunk->getIndexX() << ", " << chunk->getIndexZ() << "' because neighboring chunks are not generated." << std::endl;
            }
            // Will need to revisit another frame when neighbors are generated
            subchunksStillWaiting.push_back({key.x, key.y, key.z});
            continue;
        }

        if constexpr (debugEnabled) {
            std::cout << "Queuing mesh gen job for subchunk '" << chunk->getIndexX() << ", " << key.y << ", " << chunk->getIndexZ() << "'" << std::endl;
        }

        // Queue the mesh generation job for the subchunk
        SubchunkMeshGenerationData meshData;
        meshData.x = chunk->getIndexX() * CHUNK_SIZE;
        meshData.y = key.y * CHUNK_SIZE;
        meshData.z = chunk->getIndexZ() * CHUNK_SIZE;
        meshData.center = subchunk->blockIds;
        meshData.up = key.y == SUBCHUNKS_PER_CHUNK - 1 ? nullptr : chunk->getSubchunks()[key.y + 1]->blockIds;
        meshData.down = key.y == 0                     ? nullptr : chunk->getSubchunks()[key.y - 1]->blockIds;
        meshData.left = westChunkIt->second->getSubchunks()[key.y]->blockIds;
        meshData.right = eastChunkIt->second->getSubchunks()[key.y]->blockIds;
        meshData.front = southChunkIt->second->getSubchunks()[key.y]->blockIds;
        meshData.back = northChunkIt->second->getSubchunks()[key.y]->blockIds;
        workerPool.enqueue([this, meshData = std::move(meshData), chunkIndexX = chunk->getIndexX(), chunkIndexZ = chunk->getIndexZ(), key]() {
            auto subchunkMesh = generateMesh(meshData);
            meshGenerationResultQueue.push({chunkIndexX, key.y, chunkIndexZ, std::move(subchunkMesh)});
        });

        subchunk->setState(SubchunkState::MeshQueued);
    }

    // Re-queue subchunks that are still waiting for neighbors
    subchunksToMesh.swap(subchunksStillWaiting);
}


void World::applyMeshGenResults()
{
    // Grab all finished mesh generation jobs
    auto meshJobResults = meshGenerationResultQueue.drain();
    // Populate the actual chunks with the generated mesh data
    while (!meshJobResults.empty()) {
        auto result = std::move(meshJobResults.front());
        meshJobResults.pop();

        uint64_t key = packChunkIndex(result.chunkIndexX, result.chunkIndexZ);
        auto chunkIt = loadedChunks.find(key);
        // Ensure the chunk exists before attempting to populate it with mesh data
        // This may happen if the chunk was unloaded before the job finished
        if (chunkIt == loadedChunks.end())
            continue;

        // Ensure the subchunk still exists
        auto& subchunk = chunkIt->second->subchunks[result.subchunkIndex];
        if (!subchunk)
            continue;

        // Ensure subchunk was previously queued (for if a chunk was unloaded and reloaded, or during block updates)
        if (subchunk->getState() != SubchunkState::MeshQueued)
            continue;

        if constexpr (debugEnabled) {
            std::cout << "Processing mesh generation result for subchunk '" << result.chunkIndexX << ", " << result.subchunkIndex << ", " << result.chunkIndexZ << "'" << std::endl;
        }

        auto& chunk = chunkIt->second;
        subchunk->meshData = std::move(result.mesh);

        subchunk->setState(SubchunkState::MeshReadyNotUploaded);

        // Mark the subchunk as ready to be uploaded in the next frame
        subchunksToUpload.push_back(glm::ivec3(result.chunkIndexX, result.subchunkIndex, result.chunkIndexZ));
    }
}

void World::uploadMeshesForChunksThatNeedIt (FrameInfo &frameInfo) {
    auto currentCentralChunkIndices = convertWorldPosToChunkIndex (
        currentLoadPosition.x,
        currentLoadPosition.y,
        currentLoadPosition.z
    );
    int loadDistance = chunkRenderDistance;
    int chunkLowerBoundX = currentCentralChunkIndices[0] - loadDistance;
    int chunkUpperBoundX = currentCentralChunkIndices[0] + loadDistance;
    int chunkLowerBoundZ = currentCentralChunkIndices[2] - loadDistance;
    int chunkUpperBoundZ = currentCentralChunkIndices[2] + loadDistance;
    subchunksStillWaiting.clear();
    subchunksStillWaiting.reserve(subchunksToUpload.size());
    for (size_t i = 0; i < subchunksToUpload.size(); i++) {
        auto& key = subchunksToUpload[i];
        if (frameInfo.bufferUploadsLeftForFrame <= 0)
        {
            // Requeue the remaining subchunks since we dont want to lose them
            subchunksStillWaiting.insert(
                subchunksStillWaiting.end(),
                subchunksToUpload.begin() + i,
                subchunksToUpload.end()
            );
            break;
        }

        int32_t x = key.x;
        int32_t z = key.z;
        uint64_t packedKey = packChunkIndex(x, z);
        auto chunkIt = loadedChunks.find (packedKey);

        // Ensure chunk exists (skip if not loaded anymore)
        if (chunkIt == loadedChunks.end())
            continue;
        auto& chunk = chunkIt->second;

        // Ensure chunk is still within render distance
        // This check guards against loaded chunks outside of the render distance
        int chunkIndexX = key.x;
        int chunkIndexZ = key.z;
        bool isWithinBoundsX = chunkLowerBoundX <= chunkIndexX &&
            chunkIndexX <= chunkUpperBoundX;
        bool isWithinBoundsZ = chunkLowerBoundZ <= chunkIndexZ &&
            chunkIndexZ <= chunkUpperBoundZ;
        if (!isWithinBoundsX || !isWithinBoundsZ) {
            subchunksStillWaiting.push_back(key);
            continue;
        }

        // Ensure the chunk is still ready for mesh generation
        // Could happen if chunk unloads and reloads and is not yet ready for mesh upload
        if (chunk->getState() != ChunkState::Ready)
            continue;

        auto &subchunk = chunk->getSubchunks()[key.y];
        // Ensure the subchunk exists and needs an upload
        if (!subchunk || subchunk->getState() != SubchunkState::MeshReadyNotUploaded || subchunk->blockIds == nullptr)
            continue;

        // Ensure there is something to upload (either solid or water mesh)
        // This shouldnt be the case if the mesh is to be uploaded
        if (subchunk->meshData.solidMesh.vertices.empty() && subchunk->meshData.waterMesh.vertices.empty())
            continue;

        if constexpr (debugEnabled) {
            std::cout << "Uploading subchunk mesh '"
                      << subchunk->chunkIndexX << ", "
                      << subchunk->subchunkIndexY << ", "
                      << subchunk->chunkIndexZ
                      << "' (Solid: " << subchunk->meshData.solidMesh.vertices.size()
                      << " vertices, " << subchunk->meshData.solidMesh.indices.size()
                      << " indices, Water: " << subchunk->meshData.waterMesh.vertices.size()
                      << " vertices, " << subchunk->meshData.waterMesh.indices.size()
                      << " indices)" << std::endl;
        }

        // Migrate the generated vertices and indices to GPU buffers
        if (!subchunk->meshData.solidMesh.vertices.empty()) {
            createVertexBufferForSolidBlocks(subchunk.get(), frameInfo);
            createIndexBufferForSolidBlocks(subchunk.get(), frameInfo);
        }
        if (!subchunk->meshData.waterMesh.vertices.empty()) {
            createVertexBufferForWater(subchunk.get(), frameInfo);
            createIndexBufferForWater(subchunk.get(), frameInfo);
        }

        // Only decrement once per subchunk, not per mesh
        frameInfo.bufferUploadsLeftForFrame--;

        // Even though the upload is async, we consider the subchunk ready immediately after issuing the upload commands.
        // The GPU will wait for these to finish
        subchunk->setState(SubchunkState::Ready);

        // Add to draw list so the world knows to start drawing this subchunk in this frame
        addToReadyList(subchunk.get());
    }

    // Re-queue subchunks that are still waiting
    subchunksToUpload.swap(subchunksStillWaiting);
}

void World::createVertexBufferForSolidBlocks(Subchunk* subchunk, FrameInfo &frameInfo) {
    const auto& vertices = subchunk->meshData.solidMesh.vertices;
    uint32_t vertexCount = static_cast<uint32_t>(vertices.size());
    assert(vertexCount >= 3 && "Vertex count must be at least 3");
    uint32_t vertexSize = sizeof(vertices[0]);
    VkDeviceSize bufferSize = vertexSize * vertexCount;

    // GPU cannot read from host heap memory directly (not driver-allocated), so we first
    // copy into a staging buffer: memory the Vulkan driver allocated as HOST_VISIBLE,
    // meaning both the CPU (via map/write) and GPU (via DMA) can access it.
    std::unique_ptr<VoxBuffer> stagingBuffer = std::make_unique<VoxBuffer>(
        device,
        vertexSize,
        vertexCount,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VMA_MEMORY_USAGE_AUTO,
        VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT
    );
    stagingBuffer->map();
    stagingBuffer->writeToBuffer((void*)vertices.data());

    // Ensure previous GPU buffer is deleted before allocating a new one
    auto &solidMesh = subchunk->getMeshDeviceData().solid;
    if (solidMesh) {
        solidVertexBufferArena->deferFree(solidMesh.vertexSlice, frameInfo.frameIndex);
    }

    // Create the GPU-only buffer from the arena
    solidMesh.vertexSlice = solidVertexBufferArena->allocate(bufferSize);
    // Ensure buffer created successfully
    if (solidMesh.vertexSlice.allocation == VK_NULL_HANDLE) {
        throw std::runtime_error("Failed to allocate vertex buffer for solid mesh");
    }

    // copy the data from the staging buffer (host) to the GPU buffer (device) across PCIe.
    device.recordCopyBuffer(
        frameInfo.commandBuffer,
        stagingBuffer->getBuffer(),
        solidVertexBufferArena->getBuffer().getBuffer(),
        bufferSize,
        0,
        solidMesh.vertexSlice.offset
    );

    // Schedule the staging buffer for deletion after the GPU has finished using it
    // We need this as the copy command is async
    bufferDeletionQueue.push(frameInfo.frameIndex, std::move(stagingBuffer));
}

void World::createIndexBufferForSolidBlocks(Subchunk* subchunk, FrameInfo &frameInfo) {
    auto& indices = subchunk->meshData.solidMesh.indices;
    uint32_t indexCount = static_cast<uint32_t>(indices.size());
    uint32_t indexSize = sizeof(indices[0]);
    VkDeviceSize bufferSize = indexSize * indexCount;

    // GPU cannot read from host heap memory directly (not driver-allocated), so we first
    // copy into a staging buffer: memory the Vulkan driver allocated as HOST_VISIBLE,
    // meaning both the CPU (via map/write) and GPU (via DMA) can access it.
    std::unique_ptr<VoxBuffer> stagingBuffer = std::make_unique<VoxBuffer>(
        device,
        indexSize,
        indexCount,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VMA_MEMORY_USAGE_AUTO,
        VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT
    );
    stagingBuffer->map();
    stagingBuffer->writeToBuffer((void*)indices.data());

    // Ensure previous GPU buffer is deleted before allocating a new one
    auto &solidMesh = subchunk->getMeshDeviceData().solid;
    if (solidMesh) {
        sharedIndexBufferArena->deferFree(solidMesh.indexSlice, frameInfo.frameIndex);
    }

    // Create the GPU-only buffer from the arena
    solidMesh.indexSlice = sharedIndexBufferArena->allocate(bufferSize);
    solidMesh.indexCount = indexCount;
    // Ensure buffer created successfully
    if (solidMesh.indexSlice.allocation == VK_NULL_HANDLE) {
        throw std::runtime_error("Failed to allocate index buffer for solid mesh");
    }

    // copy the data from the staging buffer (host) to the GPU buffer (device) across PCIe.
    device.recordCopyBuffer(
        frameInfo.commandBuffer,
        stagingBuffer->getBuffer(),
        sharedIndexBufferArena->getBuffer().getBuffer(),
        bufferSize,
        0,
        solidMesh.indexSlice.offset
    );

    // Schedule the staging buffer for deletion after the GPU has finished using it
    // We need this as the copy command is async
    bufferDeletionQueue.push(frameInfo.frameIndex, std::move(stagingBuffer));
}

void World::createVertexBufferForWater(Subchunk* subchunk, FrameInfo &frameInfo) {
    const auto& vertices = subchunk->meshData.waterMesh.vertices;
    uint32_t vertexSize = sizeof(vertices[0]);
    uint32_t vertexCount = static_cast<uint32_t>(vertices.size());
    assert(vertexCount >= 3 && "Vertex count must be at least 3");
    VkDeviceSize bufferSize = vertexSize * vertexCount;

    // GPU cannot read from host heap memory directly (not driver-allocated), so we first
    // copy into a staging buffer: memory the Vulkan driver allocated as HOST_VISIBLE,
    // meaning both the CPU (via map/write) and GPU (via DMA) can access it.
    std::unique_ptr<VoxBuffer> stagingBuffer = std::make_unique<VoxBuffer>(
        device,
        vertexSize,
        vertexCount,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VMA_MEMORY_USAGE_AUTO,
        VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT
    );
    stagingBuffer->map();
    stagingBuffer->writeToBuffer((void*)vertices.data());

    // Ensure previous GPU buffer is deleted before allocating a new one
    auto &waterMesh = subchunk->getMeshDeviceData().water;
    if (waterMesh) {
        waterVertexBufferArena->deferFree(waterMesh.vertexSlice, frameInfo.frameIndex);
    }

    // Create the GPU-only buffer from the arena
    waterMesh.vertexSlice = waterVertexBufferArena->allocate(bufferSize);
    // Ensure buffer created successfully
    if (waterMesh.vertexSlice.allocation == VK_NULL_HANDLE) {
        throw std::runtime_error("Failed to allocate vertex buffer for water mesh");
    }

    // copy the data from the staging buffer (host) to the GPU buffer (device) across PCIe.
    device.recordCopyBuffer(
        frameInfo.commandBuffer,
        stagingBuffer->getBuffer(),
        waterVertexBufferArena->getBuffer().getBuffer(),
        bufferSize,
        0,
        waterMesh.vertexSlice.offset
    );

    // Schedule the staging buffer for deletion after the GPU has finished using it
    // We need this as the copy command is async
    bufferDeletionQueue.push(frameInfo.frameIndex, std::move(stagingBuffer));
}

void World::createIndexBufferForWater(Subchunk* subchunk, FrameInfo &frameInfo) {
    const auto& indices = subchunk->meshData.waterMesh.indices;
    uint32_t indexSize = sizeof(indices[0]);
    uint32_t indexCount = static_cast<uint32_t>(indices.size());
    VkDeviceSize bufferSize = indexSize * indexCount;

    // GPU cannot read from host heap memory directly (not driver-allocated), so we first
    // copy into a staging buffer: memory the Vulkan driver allocated as HOST_VISIBLE,
    // meaning both the CPU (via map/write) and GPU (via DMA) can access it.
    std::unique_ptr<VoxBuffer> stagingBuffer = std::make_unique<VoxBuffer>(
        device,
        indexSize,
        indexCount,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VMA_MEMORY_USAGE_AUTO,
        VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT
    );
    stagingBuffer->map();
    stagingBuffer->writeToBuffer((void*)indices.data());

    // Ensure previous GPU buffer is deleted before allocating a new one
    auto &waterMesh = subchunk->getMeshDeviceData().water;
    if (waterMesh) {
        sharedIndexBufferArena->deferFree(waterMesh.indexSlice, frameInfo.frameIndex);
    }

    // Create the GPU-only buffer from the arena
    waterMesh.indexSlice = sharedIndexBufferArena->allocate(bufferSize);
    waterMesh.indexCount = indexCount;
    // Ensure buffer created successfully
    if (waterMesh.indexSlice.allocation == VK_NULL_HANDLE) {
        throw std::runtime_error("Failed to allocate index buffer for water mesh");
    }

    // copy the data from the staging buffer (host) to the GPU buffer (device) across PCIe.
    device.recordCopyBuffer(
        frameInfo.commandBuffer,
        stagingBuffer->getBuffer(),
        sharedIndexBufferArena->getBuffer().getBuffer(),
        bufferSize,
        0,
        waterMesh.indexSlice.offset
    );

    // Schedule the staging buffer for deletion after the GPU has finished using it
    // We need this as the copy command is async
    bufferDeletionQueue.push(frameInfo.frameIndex, std::move(stagingBuffer));
}

void World::frustumCullSubchunks(FrameInfo &frameInfo) {
    Frustum frustum = frameInfo.camera.calculateFrustum();
    if (frameInfo.debugState.freezeFrustum)
        frustum = frameInfo.debugState.frozenFrustum;

    // Clear visible subchunks from previous frame
    visibleSubchunks.clear();

    for (auto subchunk : subchunksWithReadyMeshes) {
        // Skip empty subchunks
        if (!subchunk) continue;

        // Skip subchunks that have no mesh (vertex count is 0)
        // This should not happen
        if (!subchunk->hasMesh()) continue;

        // Ensure subchunk is within camera frustum (using fast AABB-Frustum test)
        bool insideFrustum = true;
        const std::array<glm::vec4, 6> planes = {frustum.left, frustum.right, frustum.bottom, frustum.top, frustum.near, frustum.far};
        for (const glm::vec4& plane : planes) {
            // Furthest away point along the plane normal
            glm::vec3 furthestAwayPoint{};
            furthestAwayPoint.x = (plane.x >= 0) ? subchunk->aabbMax.x : subchunk->aabbMin.x;
            furthestAwayPoint.y = (plane.y >= 0) ? subchunk->aabbMax.y : subchunk->aabbMin.y;
            furthestAwayPoint.z = (plane.z >= 0) ? subchunk->aabbMax.z : subchunk->aabbMin.z;
            // If the check returns negative, then the entire subchunk is on the opposite side of the frustum plane's inward normal
            // Aka, completely outside of the frustum
            if (glm::dot(glm::vec3(plane), furthestAwayPoint) + plane.w < 0) {
                insideFrustum = false;
                break;
            }
        }
        if (!insideFrustum) continue;

        // Subchunk should be visible and in the camera frustum
        visibleSubchunks.push_back(subchunk);
    }
}

} // namespace vox