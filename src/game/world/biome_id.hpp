#pragma once

namespace vox {

enum class Elevation {
    Ocean = 0,
    Beach = 1,
    Land  = 2
};

// Ids for different biomes
enum class BiomeId {
    // Ocean
    ColdOcean        =  0,
    Ocean            =  1,
    WarmOcean        =  2,
    // Beach
    ColdBeach        =  3,
    Beach            =  4,
    WarmBeach        =  5,
    // Land
    Tundra           =  6,
    Taiga            =  7,
    Desert           =  8,
    Grassland        =  9,
    Savanna          = 10,
    TemperateForest  = 11,
    TropicalForest   = 12,
    Rainforest       = 13,
};

constexpr const char* BiomeStrings[] = {
    "ColdOcean",
    "Ocean",
    "WarmOcean",
    "ColdBeach",
    "Beach",
    "WarmBeach",
    "Tundra",
    "Taiga",
    "Desert",
    "Grassland",
    "Savanna",
    "TemperateForest",
    "TropicalForest",
    "Rainforest"
};


} // namespace vox