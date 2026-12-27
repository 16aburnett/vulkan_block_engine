#pragma once

#include "chunk_data.hpp"
#include "world_common.hpp"
#include "biome_id.hpp"

#include "../../external/FastNoiseLite/FastNoiseLite.h"

#include <cstdint>
#include <vector>

namespace vox {

/// The result of terrain generation for a specific chunk
/// @param chunkIndexX The X index of the chunk
/// @param chunkIndexZ The Z index of the chunk
/// @param chunkData The generated chunk data
struct TerrainGenerationResultData {
    int32_t chunkIndexX;
    int32_t chunkIndexZ;
    std::shared_ptr<ChunkData> chunkData;
};

std::shared_ptr<ChunkData> generateFlatTerrain(int32_t chunkIndexX, int32_t chunkIndexZ);
std::shared_ptr<ChunkData> generateSimpleTerrain(int32_t chunkIndexX, int32_t chunkIndexZ);

class TerrainGenerator {
public:
    TerrainGenerator();
    std::shared_ptr<ChunkData> generateTerrain(int32_t worldX, int32_t worldZ);

    /// Generates the base terrain for a chunk (surface blocks, dirt, stone, water)
    /// @param chunk The chunk to generate terrain for
    /// @param worldX The X coordinate of the chunk in the world
    /// @param worldZ The Z coordinate of the chunk in the world
    void generateBaseTerrain(ChunkData& chunk, int32_t worldX, int32_t worldZ);

    /// Returns the elevation value at the specified world coordinates
    /// @param worldX The X coordinate in the world
    /// @param worldZ The Z coordinate in the world
    /// @return The elevation value at the specified coordinates
    uint32_t getElevation(int32_t worldX, int32_t worldZ);

    /// Returns the biome value at the specified world coordinates
    /// @param worldX The X coordinate in the world
    /// @param worldZ The Z coordinate in the world
    /// @return The biome value at the specified coordinates
    BiomeId getBiome(int32_t worldX, int32_t worldZ);
    /// Returns the temperature value at the specified world coordinates
    /// @param worldX The X coordinate in the world
    /// @param worldZ The Z coordinate in the world
    /// @return The temperature value at the specified coordinates
    int getTemperature(int32_t worldX, int32_t worldZ);

    /// Returns the precipitation value at the specified world coordinates
    /// @param worldX The X coordinate in the world
    /// @param worldZ The Z coordinate in the world
    /// @return The precipitation value at the specified coordinates
    int getPrecipitation(int32_t worldX, int32_t worldZ);

    /// Generates resources for a chunk (e.g., ores, and other underground resources)
    /// @param chunk The chunk to generate resources for
    /// @param worldX The X coordinate of the chunk in the world
    /// @param worldZ The Z coordinate of the chunk in the world
    void generateResources(ChunkData& chunk, int32_t worldX, int32_t worldZ);

    /// Generates vegetation for a chunk (e.g., trees, grass, flowers, cacti)
    /// @param chunk The chunk to generate vegetation for
    /// @param worldX The X coordinate of the chunk in the world
    /// @param worldZ The Z coordinate of the chunk in the world
    void generateVegetation(ChunkData& chunk, int32_t worldX, int32_t worldZ);
private:
    uint32_t seed = 0;

    // Elevation parameters
    uint32_t elevationSeed = seed;
    double noiseScale = 0.003;
    double elevationRoughnessNoiseScale = noiseScale * 10;
    double elevationRoughnessFactor = 0.2;
    double noiseOffsetx = 0.5;
    double noiseOffsetz = 0.5;
    int seaLevel = CHUNK_HEIGHT / 2;
    FastNoiseLite elevationNoise;

    // Temperature
    // Using a different seed so this noise differs from others
    // Still based on the main seed so terrain will be reproducable
    uint32_t temperatureSeed = seed + 1234;
    double temperatureNoiseScale = 0.0005;
    double temperatureRoughnessNoiseScale = temperatureNoiseScale * 10;
    double temperatureRoughnessFactor = 0.2;
    FastNoiseLite temperatureNoise;
    
    // Precipitation
    // Using a different seed so this noise differs from others
    // Still based on the main seed so terrain will be reproducable
    uint32_t precipitationSeed = seed + 4321;
    double precipitationNoiseScale = 0.0005;
    double precipitationRoughnessNoiseScale = precipitationNoiseScale * 10;
    double precipitationRoughnessFactor = 0.2;
    FastNoiseLite precipitationNoise;

    // Resource generation parameters
    uint32_t resourceSeed = seed;
    FastNoiseLite resourceNoise;
    std::vector<BlockId> resourceBlockIds;

};

} // namespace vox
