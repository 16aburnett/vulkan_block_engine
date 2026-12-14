#include "world.hpp"

#include "chunk.hpp"

#include <chrono>
#include <iostream>

namespace vox {

World::World(VoxDevice& device, VoxTexture& textureAtlas, BufferDeletionQueue& bufferDeletionQueue) : device(device), textureAtlas(textureAtlas), bufferDeletionQueue(bufferDeletionQueue) {
    pregenerateChunks();
}

World::~World() {}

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

uint64_t World::packChunkIndex (int32_t i, int32_t k) {
    uint64_t unsignedi = static_cast<uint64_t>(i) & 0xFFFFFFFF;
    uint64_t unsignedk = static_cast<uint64_t>(k) & 0xFFFFFFFF;
    return (unsignedi << 32) | unsignedk;
}

void World::pregenerateChunks () {
    std::cout << "Pre-generating World..." << std::endl;
    // Unload chunks that are outside the render distance
    unloadChunksOutsideRenderDistance (0);

    // Load chunks that are within the render distance
    loadChunksInRenderDistance ();

    // Generate terrain for all empty loaded chunks
    generateTerrainForEmptyChunks (true);

    // Update the meshes of any chunk that changed
    generateMeshesForChunksThatNeedIt ();

    // FIXME: We need frameinfo but that doesnt exist at this point
    // uploadMeshesForChunksThatNeedIt ();

    std::cout << "Finished pre-generating world" << std::endl;
}

// Unloads chunks that are outside of the chunk render distance.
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
        // This chunk is not within the bounds,
        // remove it
        chunk->disposeMeshes(currentFrame);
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
        std::cout << "Chunk '" << chunkIndexX << ", " << chunkIndexZ << "' was removed" << std::endl;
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
            // chunk was not previously loaded, need to create a new chunk
            loadedChunks.try_emplace(key, std::make_unique<Chunk>(device, *this, x, z, textureAtlas, bufferDeletionQueue));
            std::cout << "Chunk '" << x << ", " << z << "' was loaded" << std::endl;
        }
    }
}

// Attempts to generate terrain for chunks if the terrain generation
// delay is over.
void World::generateTerrainForEmptyChunks (bool shouldGenerateAll)
{
    // double now = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000000.0;
    // if (now - lastChunkGenerationTime >= chunkGenerationDelay)
    // {
        for (auto& [key, chunk] : loadedChunks)
        {
            // Ensure chunk needs terrain generation
            if (chunk->getState() != ChunkState::Empty)
                continue;
            // terrainGenerator.generateTerrainForChunk (
            //     chunk->chunkPosX,
            //     chunk->chunkPosZ
            // );
            chunk->setState(ChunkState::TerrainQueued);

            // We will want this running on a separate thread
            // TEMP: Generate terrain for the chunk stack
            std::cout << "Generating terrain for chunk '" << chunk->getIndexX() << ", " << chunk->getIndexZ() << "'" << std::endl;
            // Just generate a flat world for now
            for (int i = 0; i < SUBCHUNK_SIZE; ++i) {
                for (int k = 0; k < SUBCHUNK_SIZE; ++k) {
                    int y = 5 + i + k;
                    chunk->setBlockId(i, y, k, BlockId::Grass);
                    for (int j = 0; j < 3; ++j) {
                        chunk->setBlockId(i, y - j - 1, k, BlockId::Dirt);
                    }
                    for (int j = y - 4; j >= 0; --j) {
                        chunk->setBlockId(i, j, k, BlockId::Stone);
                    }
                }
            }

            chunk->setState(ChunkState::Ready);
            // lastChunkGenerationTime = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000000.0;
            // We only want to generate terrain for 1 chunk at a time
            // if (!shouldGenerateAll)
            //     break;
        }
    // }
}

// Generates new meshes for chunks that need it.
// Chunks keep track of whether their meshes need updating
void World::generateMeshesForChunksThatNeedIt ()
{
    auto currentCentralChunkIndices = convertWorldPosToChunkIndex (
        currentLoadPosition.x,
        currentLoadPosition.y,
        currentLoadPosition.z
    );
    // This ignores the chunks that are loaded, but outside the render distance
    int32_t chunkLowerBoundX = currentCentralChunkIndices[0] - chunkRenderDistance;
    int32_t chunkUpperBoundX = currentCentralChunkIndices[0] + chunkRenderDistance;
    int32_t chunkLowerBoundZ = currentCentralChunkIndices[2] - chunkRenderDistance;
    int32_t chunkUpperBoundZ = currentCentralChunkIndices[2] + chunkRenderDistance;
    for (int32_t x = chunkLowerBoundX; x <= chunkUpperBoundX; ++x) {
        for (int32_t z = chunkLowerBoundZ; z <= chunkUpperBoundZ; ++z) {
            uint64_t key = packChunkIndex(x, z);

            // ensure chunk exists
            // this really should not happen, but check
            if (!this->loadedChunks.contains (key))
                continue;

            auto& chunk = this->loadedChunks.at (key);

            // Ensure chunk needs a new mesh
            if (!chunk->hasSubchunksThatNeedMeshGeneration())
                continue;
            // Ensure that neighboring meshes have their terrain generated
            // This is needed so that we can eliminate unneeded faces at chunk boundaries
            // This can happen if neighboring chunks are still being generated (like in the case where we do one chunk per frame)
            uint64_t northKey = packChunkIndex(chunk->getIndexX(), chunk->getIndexZ()+1);
            bool hasNorth = this->loadedChunks.contains (northKey);
            Chunk* northChunk = hasNorth ? loadedChunks.at(northKey).get() : nullptr;
            bool isNorthGenerated = hasNorth && northChunk->getState() == ChunkState::Ready;
            uint64_t eastKey  = packChunkIndex(chunk->getIndexX()+1, chunk->getIndexZ());
            bool hasEast = this->loadedChunks.contains (eastKey);
            Chunk* eastChunk = hasEast ? loadedChunks.at(eastKey).get() : nullptr;
            bool isEastGenerated = hasEast && eastChunk->getState() == ChunkState::Ready;
            uint64_t southKey = packChunkIndex(chunk->getIndexX(), chunk->getIndexZ()-1);
            bool hasSouth = this->loadedChunks.contains (southKey);
            Chunk* southChunk = hasSouth ? loadedChunks.at(southKey).get() : nullptr;
            bool isSouthGenerated = hasSouth && southChunk->getState() == ChunkState::Ready;
            uint64_t westKey  = packChunkIndex(chunk->getIndexX()-1, chunk->getIndexZ());
            bool hasWest = this->loadedChunks.contains (westKey);
            Chunk* westChunk = hasWest ? loadedChunks.at(westKey).get() : nullptr;
            bool isWestGenerated = hasWest && westChunk->getState() == ChunkState::Ready;
            if (!isNorthGenerated
                || !isEastGenerated
                || !isSouthGenerated
                || !isWestGenerated) {
                std::cout << "Skipping mesh generation for chunk '" << chunk->getIndexX() << ", " << chunk->getIndexZ() << "' because neighboring chunks are not generated." << std::endl;
                continue;
            }

            std::cout << "Generating meshes for chunk '" << chunk->getIndexX() << ", " << chunk->getIndexZ() << "'" << std::endl;
            chunk->generateMeshes({northChunk, southChunk, eastChunk, westChunk});
        }
    }
}

void World::uploadMeshesForChunksThatNeedIt (FrameInfo &frameInfo) {
    auto currentCentralChunkIndices = convertWorldPosToChunkIndex (
        currentLoadPosition.x,
        currentLoadPosition.y,
        currentLoadPosition.z
    );
    // This ignores the chunks that are loaded, but outside the render distance
    int32_t chunkLowerBoundX = currentCentralChunkIndices[0] - chunkRenderDistance;
    int32_t chunkUpperBoundX = currentCentralChunkIndices[0] + chunkRenderDistance;
    int32_t chunkLowerBoundZ = currentCentralChunkIndices[2] - chunkRenderDistance;
    int32_t chunkUpperBoundZ = currentCentralChunkIndices[2] + chunkRenderDistance;
    for (int32_t x = chunkLowerBoundX; x <= chunkUpperBoundX; ++x) {
        for (int32_t z = chunkLowerBoundZ; z <= chunkUpperBoundZ; ++z) {
            if (frameInfo.bufferUploadsLeftForFrame <= 0) {
                break; // Stop uploading if we've reached the limit for this frame
            }
            uint64_t key = packChunkIndex(x, z);

            // ensure chunk exists
            // this really should not happen, but check
            if (!this->loadedChunks.contains (key))
                continue;

            auto& chunk = this->loadedChunks.at (key);

            // Ensure chunk needs a new mesh
            if (!chunk->hasSubchunksThatNeedToUploadMesh())
                continue;

            chunk->uploadMeshes(frameInfo);
        }
    }
}

void World::update(FrameInfo &frameInfo, glm::vec3 playerPosition) {
    if (shouldLoadFollowPlayer)
        currentLoadPosition = playerPosition;

    auto updateStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    // Unload chunks that are outside the render distance
    auto unloadStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    unloadChunksOutsideRenderDistance (frameInfo.frameIndex);
    auto unloadEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds

    // Load chunks that are within the render distance
    auto loadStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    loadChunksInRenderDistance ();
    auto loadEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds

    // Generate terrain for empty loaded chunks
    auto terrainStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    generateTerrainForEmptyChunks ();
    auto terrainEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds

    // Update the meshes of any chunk that changed
    auto meshStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    generateMeshesForChunksThatNeedIt ();
    auto meshEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds

    // Upload the mesh data to the GPU for any chunk that has a new mesh
    auto uploadStartTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    uploadMeshesForChunksThatNeedIt (frameInfo);
    auto uploadEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds

    // this.spawnMobs ();
    
    for (const auto& [key, chunk] : loadedChunks)
        chunk->update ();

    // Update entities
    // for (const auto& entity : getEntities ())
    // {
    //     entity.update (deltaTime);
    //     updateEntitysContainingChunk (entity);
    // }

    auto updateEndTimeMs = std::chrono::high_resolution_clock::now().time_since_epoch().count() / 1000000; // Convert to milliseconds
    const int reportThresholdMs = 5;
    if (updateEndTimeMs - updateStartTimeMs > reportThresholdMs)
        std::cout << "World update took " << (updateEndTimeMs - updateStartTimeMs) << " ms"
            << " (Unload: " << (unloadEndTimeMs - unloadStartTimeMs) << " ms, Load: "
            << (loadEndTimeMs - loadStartTimeMs) << " ms, Terrain: "
            << (terrainEndTimeMs - terrainStartTimeMs) << " ms, Mesh: "
            << (meshEndTimeMs - meshStartTimeMs) << " ms, Upload: "
            << (uploadEndTimeMs - uploadStartTimeMs) << " ms, Uploads: "
            << (MAX_BUFFER_UPLOADS_PER_FRAME - frameInfo.bufferUploadsLeftForFrame) << ")" << std::endl;
}

} // namespace vox