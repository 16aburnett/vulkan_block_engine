#pragma once

#include "biome_id.hpp"
#include "block_id.hpp"
#include "chunk_data.hpp"
#include "feature_generation.hpp"

#include <random>

namespace vox {

typedef void (*TreeGeneratorFunction)(ChunkData& chunk, int x, int y, int z, std::mt19937& vegetationRNG);

struct BiomeStaticData {
    BiomeId id;
    Elevation elevation;
    int precipitationLow;
    int precipitationHigh;
    int temperatureLow;
    int temperatureHigh;
    BlockId surfaceBlock;
    TreeGeneratorFunction treeGenerator;
    float treeDensity;
    // MobId spawnableMobs[];
};

// Note: order must match enum order
inline constexpr BiomeStaticData biomeStaticData[] = {
    // Elevation: Ocean
    {
        BiomeId::ColdOcean,
        Elevation::Ocean,
        0,
        500,
        -15,
        0,
        BlockId::Sand,
        nullptr,
        0.0,
        // spawnableMobs: []
    },
    {
        BiomeId::Ocean,
        Elevation::Ocean,
        0,
        500,
        0,
        15,
        BlockId::Sand,
        nullptr,
        0.0,
        // spawnableMobs: []
    },
    {
        BiomeId::WarmOcean,
        Elevation::Ocean,
        0,
        500,
        15,
        30,
        BlockId::Sand,
        nullptr,
        0.0,
        // spawnableMobs: []
    },
    // Elevation: Beach
    {
        BiomeId::ColdBeach,
        Elevation::Beach,
        0,
        500,
        -15,
        0,
        BlockId::Sand,
        nullptr,
        0.0,
        // spawnableMobs: []
    },
    {
        BiomeId::Beach,
        Elevation::Beach,
        0,
        500,
        0,
        15,
        BlockId::Sand,
        nullptr,
        0.0,
        // spawnableMobs: []
    },
    {
        BiomeId::WarmBeach,
        Elevation::Beach,
        0,
        500,
        15,
        30,
        BlockId::Sand,
        nullptr,
        0.0,
        // spawnableMobs: []
    },
    // Elevation: Land
    {
        BiomeId::Tundra,
        Elevation::Land,
        0,
        500,
        -15,
        -5,
        BlockId::ColdGrass,
        nullptr,
        0.0,
        // spawnableMobs: []
    },
    {
        BiomeId::Taiga,
        Elevation::Land,
        50,
        500,
        -5,
        0,
        BlockId::ColdGrass,
        generatePineTree,
        0.01,
        // spawnableMobs: []
    },
    {
        BiomeId::Desert,
        Elevation::Land,
        0,
        50,
        -5,
        30,
        BlockId::Sand,
        generateCactus,
        0.0025,
        // spawnableMobs: []
    },
    {
        BiomeId::Grassland,
        Elevation::Land,
        50,
        150,
        0,
        15,
        BlockId::Grass,
        generateOakTree,
        0.0001,
        // spawnableMobs: [MobId.Cow, MobId.Chicken]
    },
    {
        BiomeId::Savanna,
        Elevation::Land,
        50,
        150,
        15,
        30,
        BlockId::AridGrass,
        generateAcaciaTree,
        0.0005,
        // spawnableMobs: [MobId.Cow, MobId.Chicken]
    },
    {
        BiomeId::TemperateForest,
        Elevation::Land,
        150,
        500,
        0,
        15,
        BlockId::Grass,
        generateOakTree,
        0.009,
        // spawnableMobs: [MobId.Cow, MobId.Chicken]
    },
    {
        BiomeId::TropicalForest,
        Elevation::Land,
        150,
        250,
        15,
        30,
        BlockId::TropicalGrass,
        generateOakTree,
        0.02,
        // spawnableMobs: [MobId.Cow, MobId.Chicken]
    },
    {
        BiomeId::Rainforest,
        Elevation::Land,
        250,
        500,
        15,
        30,
        BlockId::TropicalGrass,
        generateJungleTree,
        0.01,
        // spawnableMobs: [MobId.Cow, MobId.Chicken]
    },

};


} // namespace vox