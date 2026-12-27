#pragma once

#include "block_id.hpp"

#include <cstdint>

namespace vox {

struct FaceTextureIds {
    uint32_t top;
    uint32_t front;
    uint32_t back;
    uint32_t left;
    uint32_t right;
    uint32_t bottom;
};

struct ResourceGeneration {
    double scale;
    double scarcity;
    double offset;
    int maxHeight;
};

struct BlockStaticData {
    BlockId id;
    const char* name;
    uint32_t color;
    bool isTransparent;
    FaceTextureIds textureIds; // 1 per face
    bool isResource;
    ResourceGeneration resourceGeneration;
    // ItemId itemToDrop;
    float mineDuration;
    // ToolType preferredTool;
};

inline constexpr BlockStaticData blockStaticData[] = {
    {
        BlockId::Air,
        "Air",
        0xff00ff,
        true,
        {0, 0, 0, 0, 0, 0}, // Air does not have a texture
        false,
        {},
        // null,
        0.0,
        // ToolType.None,
    },
    {
        BlockId::Grass,
        "Grass",
        0x00ff00,
        false,
        {4, 3, 3, 3, 3, 2},
        false,
        {},
        // ItemId.GrassBlock,
        0.75,
        // ToolType.Shovel,
    },
    {
        BlockId::Dirt,
        "Dirt",
        0x5C4033,
        false,
        {2, 2, 2, 2, 2, 2},
        false,
        {},
        // ItemId.DirtBlock,
        0.75,
        // ToolType.Shovel,
    },
    {
        BlockId::Stone,
        "Stone",
        0xbbbbbb,
        false,
        {1, 1, 1, 1, 1, 1},
        false,
        {},
        // ItemId.CobblestoneBlock,
        7.0,
        // ToolType.Pickaxe,
    },
    {
        BlockId::Sand,
        "Sand",
        0xffffff,
        false,
        {5, 5, 5, 5, 5, 5},
        false,
        {},
        // ItemId.SandBlock,
        0.75,
        // ToolType.Shovel,
    },
    {
        BlockId::Water,
        "Water",
        0x0000ff,
        true,
        {6, 6, 6, 6, 6, 6},
        false,
        {},
        // ItemId.WaterBlock,
        1.0,
        // ToolType.None,
    },
    {
        BlockId::Log,
        "Log",
        0x694b37,
        false,
        {8, 7, 7, 7, 7, 8},
        false,
        {},
        // ItemId.LogBlock,
        2.0,
        // ToolType.Axe,
    },
    {
        BlockId::Leaves,
        "Leaves",
        0x88ff22,
        false,
        {9, 9, 9, 9, 9, 9},
        false,
        {},
        // ItemId.LeavesBlock,
        0.5,
        // ToolType.Hoe,
    },
    {
        BlockId::CoalOre,
        "CoalOre",
        0x000,
        false,
        {16, 16, 16, 16, 16, 16},
        true,
        {
            15,
            0.91,
            0,
            -1
        },
        // itemToDrop: ItemId.Coal,
        7.0,
        // preferredTool: ToolType.Pickaxe,
    },
    {
        BlockId::IronOre,
        "IronOre",
        0xffbd8a,
        false,
        {17, 17, 17, 17, 17, 17},
        true,
        {
            16,
            0.94,
            5,
            -1
        },
        // itemToDrop: ItemId.IronIngot,
        7.0,
        // preferredTool: ToolType.Pickaxe,
    },
    {
        BlockId::GoldOre,
        "GoldOre",
        0xffff00,
        false,
        {18, 18, 18, 18, 18, 18},
        true,
        {
            10,
            0.9,
            10,
            32
        },
        // itemToDrop: ItemId.GoldIngot,
        8.0,
        // preferredTool: ToolType.Pickaxe,
    },
    {
        BlockId::DiamondOre,
        "DiamondOre",
        0x00ffff,
        false,
        {19, 19, 19, 19, 19, 19},
        true,
        {
            10,
            0.925,
            15,
            16
        },
        // itemToDrop: ItemId.Diamond,
        9.0,
        // preferredTool: ToolType.Pickaxe,
    },
    {
        BlockId::AridGrass,
        "AridGrass",
        0xbfb755,
        false,
        {21, 20, 20, 20, 20, 20},
        false,
        {},
        // ItemId::AridGrassBlock,
        0.75,
        // ToolType::Shovel,
    },
    {
        BlockId::TropicalGrass,
        "TropicalGrass",
        0x64c73f,
        false,
        {23, 22, 22, 22, 22, 2},
        false,
        {},
        // ItemId::TropicalGrassBlock,
        0.75,
        // ToolType::Shovel,
    },
    {
        BlockId::ColdGrass,
        "ColdGrass",
        0x86b783,
        false,
        {25, 24, 24, 24, 24, 2},
        false,
        {},
        // ItemId::ColdGrassBlock,
        0.75,
        // ToolType::Shovel,
    },
    {
        BlockId::Cactus,
        "Cactus",
        0x7cb342,
        false,
        {27, 26, 26, 26, 26, 27},
        false,
        {},
        // ItemId.CactusBlock,
        0.75,
        // ToolType.None,
    },
    {
        BlockId::JungleLog,
        "JungleLog",
        0x544d1a,
        false,
        {29, 28, 28, 28, 28, 29},
        false,
        {},
        // ItemId.JungleLogBlock,
        2.0,
        // ToolType.Axe,
    },
    {
        BlockId::PineLog,
        "PineLog",
        0x3a2618,
        false,
        {31, 30, 30, 30, 30, 31},
        false,
        {},
        // ItemId.PineLogBlock,
        2.0,
        // ToolType.Axe,
    },
    {
        BlockId::AcaciaLog,
        "AcaciaLog",
        0x635e5a,
        false,
        {33, 32, 32, 32, 32, 33},
        false,
        {},
        // ItemId.AcaciaLogBlock,
        2.0,
        // ToolType.Axe,
    },
    {
        BlockId::JungleLeaves,
        "JungleLeaves",
        0x59a127,
        false,
        {35, 35, 35, 35, 35, 35},
        false,
        {},
        // ItemId.JungleLeavesBlock,
        0.5,
        // ToolType.Hoe,
    },
    {
        BlockId::PineLeaves,
        "PineLeaves",
        0x3b5b36,
        false,
        {34, 34, 34, 34, 34, 34},
        false,
        {},
        // ItemId.PineLeavesBlock,
        0.5,
        // ToolType.Hoe,
    },
    {
        BlockId::AcaciaLeaves,
        "AcaciaLeaves",
        0x99a128,
        false,
        {36, 36, 36, 36, 36, 36},
        false,
        {},
        // ItemId.AcaciaLeavesBlock,
        0.5,
        // ToolType.Hoe,
    },
    {
        BlockId::OakWoodenPlanks,
        "OakWoodenPlanks",
        0xc7975c,
        false,
        {12, 12, 12, 12, 12, 12},
        false,
        {},
        // ItemId.OakWoodenPlanksBlock,
        2.0,
        // ToolType.Axe,
    },
    {
        BlockId::JungleWoodenPlanks,
        "JungleWoodenPlanks",
        0xb88763,
        false,
        {37, 37, 37, 37, 37, 37},
        false,
        {},
        // ItemId.JungleWoodenPlanksBlock,
        2.0,
        // ToolType.Axe,
    },
    {
        BlockId::PineWoodenPlanks,
        "PineWoodenPlanks",
        0x82603a,
        false,
        {38, 38, 38, 38, 38, 38},
        false,
        {},
        // ItemId.PineWoodenPlanksBlock,
        2.0,
        // ToolType.Axe,
    },
    {
        BlockId::AcaciaWoodenPlanks,
        "AcaciaWoodenPlanks",
        0xb96337,
        false,
        {39, 39, 39, 39, 39, 39},
        false,
        {},
        // ItemId.AcaciaWoodenPlanksBlock,
        2.0,
        // ToolType.Axe,
    },
    {
        BlockId::CraftingTable,
        "CraftingTable",
        0xc7975c,
        false,
        {15, 13, 13, 14, 14, 12},
        false,
        {},
        // itemToDrop: ItemId.CraftingTableBlock,
        2.0,
        // preferredTool: ToolType.Axe,
        // isInteractable: true,
        // interface: CraftingTableUI
    },
    {
        BlockId::Cobblestone,
        "Cobblestone",
        0xaaaaaa,
        false,
        {11, 11, 11, 11, 11, 11},
        false,
        {},
        // ItemId.CobblestoneBlock,
        7.0,
        // ToolType.Pickaxe,
    },
    {
        BlockId::Chest,
        "Chest",
        0xc7975c,
        false,
        {42, 40, 41, 41, 41, 42},
        false,
        {},
        // ItemId.ChestBlock,
        2.0,
        // ToolType.Axe,
        // getBlockEntity: () => {
        //     return new BlockEntity ({
        //         inventory:  new Inventory (3, 9)
        //     })
        // },
        // isInteractable: true,
        // interface: ChestUI
    },
    {
        BlockId::Furnace,
        "Furnace",
        0xbbbbbb,
        false,
        {43, 45, 44, 44, 44, 43},
        false,
        {},
        // ItemId.Furnace,
        7.0,
        // ToolType.Pickaxe,
        // getBlockEntity: () => {
        //     return new BlockEntity ({
        //         smeltInputInventory:  new Inventory (1, 1),
        //         fuelInputInventory:   new Inventory (1, 1),
        //         outputInventory:      new Inventory (1, 1),
        //         currentFuelTimeLeft:  0.0,
        //         maxFuelTime:          0.0,
        //         currentSmeltTimeLeft: 0.0,
        //         maxSmeltTime:         0.0,
        //         isSmelting:           false,
        //         itemBeingSmelted:     null
        //     }, updateFurnace)
        // },
        // isInteractable: true,
        // interface: FurnaceUI
    }
};

}