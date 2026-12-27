#include "terrain_generation.hpp"

#include "biome_data.hpp"
#include "biome_id.hpp"
#include "block_static_data.hpp"

#include <memory>
#include <random>

namespace vox {

std::shared_ptr<ChunkData> generateFlatTerrain(int32_t chunkIndexX, int32_t chunkIndexZ) {
    auto chunkData = std::make_shared<ChunkData>();

    // Generate simple terrain by setting block IDs for each subchunk
    for (int i = 0; i < SUBCHUNK_SIZE; ++i) {
        for (int k = 0; k < SUBCHUNK_SIZE; ++k) {
            int y = 5;
            chunkData->setBlockId(i, y, k, BlockId::Grass);
            for (int j = 0; j < 3; ++j) {
                chunkData->setBlockId(i, y - j - 1, k, BlockId::Dirt);
            }
            for (int j = y - 4; j >= 0; --j) {
                chunkData->setBlockId(i, j, k, BlockId::Stone);
            }
        }
    }

    return chunkData;
}

std::shared_ptr<ChunkData> generateSimpleTerrain(int32_t chunkIndexX, int32_t chunkIndexZ) {
    auto chunkData = std::make_shared<ChunkData>();

    // Generate simple terrain by setting block IDs for each subchunk
    for (int i = 0; i < SUBCHUNK_SIZE; ++i) {
        for (int k = 0; k < SUBCHUNK_SIZE; ++k) {
            int y = 5 + i + k;
            chunkData->setBlockId(i, y, k, BlockId::Grass);
            for (int j = 0; j < 3; ++j) {
                chunkData->setBlockId(i, y - j - 1, k, BlockId::Dirt);
            }
            for (int j = y - 4; j >= 0; --j) {
                chunkData->setBlockId(i, j, k, BlockId::Stone);
            }
        }
    }

    return chunkData;
}

TerrainGenerator::TerrainGenerator() {
    elevationNoise.SetSeed(seed);
    elevationNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    // FIXME: We should be setting the frequency here, instead of multiplying during generation
    elevationNoise.SetFrequency(0.5f);
    temperatureNoise.SetSeed(temperatureSeed);
    temperatureNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    temperatureNoise.SetFrequency(0.5f);
    precipitationNoise.SetSeed(precipitationSeed);
    precipitationNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    precipitationNoise.SetFrequency(0.5f);
    resourceNoise.SetSeed(resourceSeed);
    resourceNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    resourceNoise.SetFrequency(0.5f);

    // Populate resource block IDs
    resourceBlockIds.clear();
    for (int i = 0; i < static_cast<int>(BlockId::Count); ++i) {
        if (blockStaticData[i].isResource) {
            resourceBlockIds.push_back(static_cast<BlockId>(i));
        }
    }
}

std::shared_ptr<ChunkData> TerrainGenerator::generateTerrain(int32_t worldX, int32_t worldZ) {
    auto chunkData = std::make_shared<ChunkData>();
    generateBaseTerrain(*chunkData, worldX, worldZ);
    generateResources(*chunkData, worldX, worldZ);
    generateVegetation(*chunkData, worldX, worldZ);
    return chunkData;
}

void TerrainGenerator::generateBaseTerrain(ChunkData& chunk, int32_t worldX, int32_t worldZ) {
    for (int x = worldX; x < worldX + SUBCHUNK_SIZE; ++x) {
        for (int z = worldZ; z < worldZ + SUBCHUNK_SIZE; ++z) {
            const int localX = x - worldX;
            const int localZ = z - worldZ;
            const int elevation = getElevation(x, z);
            const int surfaceHeight = elevation;

            // Place surface block
            const BiomeId biome = getBiome(x, z);
            const BlockId surfaceBlock = biomeStaticData[static_cast<int>(biome)].surfaceBlock;
            chunk.setBlockId(localX, surfaceHeight, localZ, surfaceBlock);

            // Place underground dirt blocks
            const int numDirtLayers = 3;
            for (int y = surfaceHeight - 1; y >= surfaceHeight - numDirtLayers && y >= 0; --y) {
                chunk.setBlockId(localX, y, localZ, BlockId::Dirt);
            }

            // Place stone underneath dirt
            for (int y = surfaceHeight - 4; y >= 0; --y) {
                // Ensure we are still in bounds
                chunk.setBlockId(localX, y, localZ, BlockId::Stone);
            }

            // If surface was below sea level, fill with water
            if (surfaceHeight < seaLevel) {
                for (int y = surfaceHeight + 1; y <= seaLevel; ++y) {
                    chunk.setBlockId(localX, y, localZ, BlockId::Water);
                }
            }
        }
    }
}

uint32_t TerrainGenerator::getElevation(int32_t worldX, int32_t worldZ) {
    // Base layer of noise
    const double noiseRangeLow = -1 + elevationRoughnessFactor * -1;
    const double noiseRangeHigh = 1 + elevationRoughnessFactor * 1;
    const double noiseRange = noiseRangeHigh - noiseRangeLow;
    double noiseValue = elevationNoise.GetNoise(
        noiseOffsetx + noiseScale * worldX,
        noiseOffsetz + noiseScale * worldZ
    );
    // Add second layer of noise for more local variation
    const double roughness = elevationNoise.GetNoise (
        elevationRoughnessNoiseScale * worldX,
        elevationRoughnessNoiseScale * worldZ
    );
    noiseValue += elevationRoughnessFactor * roughness;
    // convert noise value to surface height
    const int maxDepthBelowSeaLevel = 20;
    const int maxLandAboveSeaLevel = 20;
    const int surfaceHeightRangeLow = seaLevel - maxDepthBelowSeaLevel;
    const int surfaceHeightRangeHigh = seaLevel + maxLandAboveSeaLevel;
    const int surfaceHeightRange = surfaceHeightRangeHigh - surfaceHeightRangeLow;
    const int surfaceHeight = static_cast<int> (
        (((noiseValue - noiseRangeLow) * surfaceHeightRange)
        / noiseRange) + surfaceHeightRangeLow
    );

    return surfaceHeight;
}

BiomeId TerrainGenerator::getBiome(int32_t worldX, int32_t worldZ) {
    const auto surfaceHeight = getElevation(worldX, worldZ);
    Elevation elevation = Elevation::Ocean;
    if (surfaceHeight < seaLevel)
        elevation = Elevation::Ocean;
    else if (surfaceHeight < seaLevel + 2)
        elevation = Elevation::Beach;
    else
        elevation = Elevation::Land;

    const auto temperature = getTemperature(worldX, worldZ);
    const auto precipitation = getPrecipitation(worldX, worldZ);

    // Find the biome that matches
    // FIXME: We should probably have a predefined biome lookup to avoid needing to search through every biome each time
    for (const auto& biomeSettings : biomeStaticData)
    {
        // Ensure elevation matches
        if (elevation != biomeSettings.elevation)
            continue;
        // Ensure temperature matches
        if (biomeSettings.temperatureLow > temperature
            || temperature >= biomeSettings.temperatureHigh)
            continue;
        // Ensure precipitation matches
        if (biomeSettings.precipitationLow > precipitation
            || precipitation >= biomeSettings.precipitationHigh)
            continue;
        // Biome matches!
        return biomeSettings.id;
    }
    // Reaches here if no biome found
    throw std::runtime_error(
        "Cannot find biome with temperature " + std::to_string(temperature) +
        " and precipitation " + std::to_string(precipitation)
    );
    return BiomeId::Beach;
    
}

int TerrainGenerator::getTemperature(int32_t worldX, int32_t worldZ) {
    // Base layer of noise
    double noiseRangeLow = -1 + temperatureRoughnessFactor * -1;
    double noiseRangeHigh = 1 + temperatureRoughnessFactor * 1;
    double noiseRange = noiseRangeHigh - noiseRangeLow;
    double noiseValue = temperatureNoise.GetNoise (
        temperatureNoiseScale * worldX, 
        temperatureNoiseScale * worldZ
    );
    // Add second layer of noise for more local variation
    double roughness = temperatureNoise.GetNoise (
        temperatureRoughnessNoiseScale * worldX,
        temperatureRoughnessNoiseScale * worldZ
    );
    noiseValue += temperatureRoughnessFactor * roughness;
    // convert noise value to Temperature range (Celcius)
    double tempRangeLow = -15;
    double tempRangeHigh = 30;
    double tempRange = tempRangeHigh - tempRangeLow;
    int temperature = std::floor (
        (((noiseValue - noiseRangeLow) * tempRange)
        / noiseRange) + tempRangeLow
    );
    return temperature;
}

int TerrainGenerator::getPrecipitation(int32_t worldX, int32_t worldZ) {
    // Base layer of noise
    double noiseRangeLow = -1 + precipitationRoughnessFactor * -1;
    double noiseRangeHigh = 1 + precipitationRoughnessFactor * 1;
    double noiseRange = noiseRangeHigh - noiseRangeLow;
    double noiseValue = precipitationNoise.GetNoise (
        precipitationNoiseScale * worldX, 
        precipitationNoiseScale * worldZ
    );
    // Add second layer of noise for more local variation
    double roughness = precipitationNoise.GetNoise (
        precipitationRoughnessNoiseScale * worldX,
        precipitationRoughnessNoiseScale * worldZ
    );
    noiseValue += precipitationRoughnessFactor * roughness;
    // convert noise value to Precipitation range (cm)
    double precipRangeLow = 0;
    double precipRangeHigh = 500;
    double precipRange = precipRangeHigh - precipRangeLow;
    int precipitation = std::floor (
        (((noiseValue - noiseRangeLow) * precipRange)
        / noiseRange) + precipRangeLow
    );
    return precipitation;
}

void TerrainGenerator::generateResources(ChunkData& chunk, int32_t worldX, int32_t worldZ) {
    for (auto resourceBlockId : resourceBlockIds) {
        const auto& resourceGen = blockStaticData[static_cast<int>(resourceBlockId)].resourceGeneration;
        const double scale = resourceGen.scale;
        const double offset = resourceGen.offset;
        const double scarcity = resourceGen.scarcity;
        int maxHeight = resourceGen.maxHeight;
        if (maxHeight < 0)
            maxHeight = CHUNK_HEIGHT;
        for (int x = worldX; x < worldX + CHUNK_SIZE; ++x) {
            for (int y = 0; y < maxHeight; ++y) {
                for (int z = worldZ; z < worldZ + CHUNK_SIZE; ++z) {
                    int localX = x - worldX;
                    int localY = y;
                    int localZ = z - worldZ;
                    double randomValue = resourceNoise.GetNoise(
                        x / scale + offset,
                        y / scale + offset,
                        z / scale + offset
                    );
                    // Ensure scarcity is not exceeded
                    if (randomValue <= scarcity)
                        continue;
                    // Ensure ore's are spawned in the ground
                    if (chunk.getBlockId(localX, localY, localZ) != BlockId::Stone)
                        continue;
                    chunk.setBlockId(localX, localY, localZ, resourceBlockId);
                }
            }
        }
    }
}

void TerrainGenerator::generateVegetation(ChunkData& chunk, int32_t worldX, int32_t worldZ) {
    // Generate vegetation for a 3x3 grid of chunks, but only update the center chunk
    // Surrounding chunks will be discarded, only the center chunk will be updated
    // This avoids edge artifacts when generating trees near chunk borders
    for (int chunki = -1; chunki <= 1; ++chunki) {
        for (int chunkj = -1; chunkj <= 1; ++chunkj) {
            int chunkWorldX = worldX + chunki * CHUNK_SIZE;
            int chunkWorldZ = worldZ + chunkj * CHUNK_SIZE;
            // RNG is created here instead of the constructor so that vegetation is deterministic
            // Applying the chunk coords to the seed will create variety between chunks.
            // There will be some repetition but it shouldnt be as noticeable due to the "* 10"
            // FIXME: Use a hash for the seed to avoid repetition
            std::mt19937 vegetationRNG(seed + chunkWorldX * 10 + chunkWorldZ);
            std::uniform_real_distribution<double> dist (0.0, 1.0);
            for (int localX = chunki * CHUNK_SIZE; localX < (chunki + 1) * CHUNK_SIZE; ++localX) {
                for (int localZ = chunkj * CHUNK_SIZE; localZ < (chunkj + 1) * CHUNK_SIZE; ++localZ) {
                    int x = worldX + localX;
                    int z = worldZ + localZ;
                    // Determine what biome this is so we know what tree to
                    // spawn and with what frequency
                    BiomeId biome = getBiome(x, z);
                    double treeDensity = biomeStaticData[static_cast<size_t>(biome)].treeDensity;

                    // Ensure that we are going to spawn a tree here
                    double randomValue = dist(vegetationRNG);
                    if (randomValue >= treeDensity)
                        continue;

                    // Determine where the surface is so we know where to where to spawn the tree
                    // FIXME: Pre-calculate the surface height map (getBiome calls this too)
                    int surfaceHeight = getElevation(x, z);

                    // Spawn tree
                    auto treeGenerator = biomeStaticData[static_cast<size_t>(biome)].treeGenerator;
                    if (treeGenerator)
                        treeGenerator (chunk, localX, surfaceHeight+1, localZ, vegetationRNG);
                }
            }
        }
    }
}

} // namespace vox