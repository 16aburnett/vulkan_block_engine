#pragma once

namespace vox {

// Enum of block IDs
// Note: uint32 might be overkill, might want to explore uint16 (65k blocks max)
enum class BlockId : int {
    Air =                 0,
    Grass =               1,
    Dirt =                2,
    Stone =               3,
    Sand =                4,
    Water =               5,
    Log =                 6,
    Leaves =              7,
    CoalOre =             8,
    IronOre =             9,
    GoldOre =             10,
    DiamondOre =          11,
    AridGrass =           12,
    TropicalGrass =       13,
    ColdGrass =           14,
    Cactus =              15,
    JungleLog =           16,
    PineLog =             17,
    AcaciaLog =           18,
    JungleLeaves =        19,
    PineLeaves =          20,
    AcaciaLeaves =        21,
    OakWoodenPlanks =     22,
    JungleWoodenPlanks =  23,
    PineWoodenPlanks =    24,
    AcaciaWoodenPlanks =  25,
    CraftingTable =       26,
    Cobblestone =         27,
    Chest =               28,
    Furnace =             29,

    // Total number of block IDs
    Count = 30
};
    
} // namespace vox