#include "feature_generation.hpp"

#include "../utils/utils.hpp"

namespace vox {

const int NORTH = 0;
const int EAST = 1;
const int SOUTH = 2;
const int WEST = 3;

// =======================================================================

void generateOakTree (ChunkData& chunk, int localX, int localY, int localZ, std::mt19937& vegetationRNG) {
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    // Place trunk
    const int trunkHeightMin = 2;
    const int trunkHeightMax = 6;
    const int trunkHeight = std::lerp (
        trunkHeightMin,
        trunkHeightMax,
        dist(vegetationRNG)
    );
    for (int i = 0; i < trunkHeight; ++i) {
        chunk.setBlockId (localX, localY+i, localZ, BlockId::Log);
    }

    // Place crown
    const int crownHeightMin = 3;
    const int crownHeightMax = 6;
    // offsetting coords so rand number is different from above
    const int crownHeight = std::lerp (
        crownHeightMin,
        crownHeightMax,
        dist(vegetationRNG)
    );
    const int crownRadiusBottom = 3;
    const int crownRadiusTop = 2;
    for (int crownRow = 0; crownRow < crownHeight; ++crownRow) {
        const int crownY = localY + trunkHeight + crownRow;
        // Place the part of the trunk that is in the crown
        if (crownRow < crownHeight - 1)
            chunk.setBlockId (localX, crownY, localZ, BlockId::Log);

        // Lerp between bottom and top radii while moving up the crown
        const float crownHeightRatio = crownRow / static_cast<float>(crownHeight);
        const int crownRadius = std::lerp (
            crownRadiusBottom,
            crownRadiusTop,
            crownHeightRatio
        );
        for (int crownX = localX-crownRadius+1; crownX < localX+crownRadius; ++crownX) {
            for (int crownZ = localZ-crownRadius+1; crownZ < localZ+crownRadius; ++crownZ) {
                // Ignore corners
                const bool isCornerX = crownX == localX-crownRadius+1
                    || crownX == localX+crownRadius-1;
                const bool isCornerZ = crownZ == localZ-crownRadius+1
                    || crownZ == localZ+crownRadius-1;
                if (isCornerX && isCornerZ)
                    continue;

                // Ensure x is in bounds
                if (crownX < 0 || crownX >= CHUNK_SIZE)
                    continue;
                // Ensure z is in bounds
                if (crownZ < 0 || crownZ >= CHUNK_SIZE)
                    continue;

                // Ensure we are not overwritting blocks
                const BlockId blockId = chunk.getBlockId (
                    crownX,
                    crownY,
                    crownZ
                );
                if (blockId != BlockId::Air)
                    continue;

                chunk.setBlockId (
                    crownX,
                    crownY,
                    crownZ,
                    BlockId::Leaves
                );
            }
        }
    }
}

// =======================================================================

void generatePineTree (ChunkData& chunk, int localX, int localY, int localZ, std::mt19937& vegetationRNG) {
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    // Place trunk
    const int trunkHeightMin = 2;
    const int trunkHeightMax = 6;
    const int trunkHeight = std::lerp (
        trunkHeightMin,
        trunkHeightMax,
        dist(vegetationRNG)
    );
    for (int i = 0; i < trunkHeight; ++i) {
        chunk.setBlockId (localX, localY+i, localZ, BlockId::PineLog);
    }

    // Place crown
    const int crownHeightMin = 8;
    const int crownHeightMax = 15;
    const int crownHeight = std::lerp (
        crownHeightMin,
        crownHeightMax,
        dist(vegetationRNG)
    );
    const int crownRadiusBottom = crownHeight / 3;
    const int crownRadiusTop = 1;
    for (int crownRow = 0; crownRow < crownHeight; ++crownRow) {
        const int crownY = localY + trunkHeight + crownRow;
        // Place the part of the trunk that is in the crown
        if (crownRow < crownHeight - 1)
            chunk.setBlockId (localX, crownY, localZ, BlockId::PineLog);
        else
            chunk.setBlockId (localX, crownY, localZ, BlockId::PineLeaves);

        // Lerp between bottom and top radii while moving up the crown
        const float crownHeightRatio = crownRow / static_cast<float>(crownHeight);
        int crownRadius = static_cast<int>(std::lerp (
            crownRadiusBottom,
            crownRadiusTop,
            crownHeightRatio
        ));
        // adjust so that alternating layers push in and out
        if (crownRow % 2 == 1)
            crownRadius -= 1;
        const int crownRadiusSquared = crownRadius * crownRadius;
        for (int crownX = localX-crownRadius+1; crownX < localX+crownRadius; ++crownX) {
            for (int crownZ = localZ-crownRadius+1; crownZ < localZ+crownRadius; ++crownZ) {
                // Ignore blocks outside of radius
                const int distSquared = static_cast<int>(distanceSquared (
                    localX,
                    localZ,
                    crownX,
                    crownZ
                ));
                if (distSquared > crownRadiusSquared)
                    continue;
                
                // Ensure we are not overwritting blocks
                const BlockId blockId = chunk.getBlockId (
                    crownX,
                    crownY,
                    crownZ
                );
                if (blockId != BlockId::Air)
                    continue;

                chunk.setBlockId (
                    crownX,
                    crownY,
                    crownZ,
                    BlockId::PineLeaves
                );
            }
        }
    }
}

// =======================================================================

void generateAcaciaTree (ChunkData& chunk, int localX, int localY, int localZ, std::mt19937& vegetationRNG) {
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    // Place trunk
    const int trunkHeightMin = 1;
    const int trunkHeightMax = 4;
    const int trunkHeight = std::lerp (
        trunkHeightMin,
        trunkHeightMax,
        dist(vegetationRNG)
    );
    for (int i = 0; i < trunkHeight; ++i) {
        chunk.setBlockId (localX, localY+i, localZ, BlockId::AcaciaLog);
    }

    const int dir = static_cast<int>(std::lerp (0, 3, dist(vegetationRNG)));
    const int height1 = static_cast<int>(std::lerp (3, 5, dist(vegetationRNG)));
    placeAcaciaBranch (chunk, localX, localY+trunkHeight, localZ, dir, 0, height1);
    const int oppositeDir = (dir + 2) % 4;
    const int height2 = static_cast<int>(std::lerp (1, 3, dist(vegetationRNG)));
    placeAcaciaBranch (
        chunk,
        localX,
        localY+trunkHeight,
        localZ,
        oppositeDir,
        0,
        height2
    );

}

// =======================================================================

void placeAcaciaCanopy (ChunkData& chunk, int localX, int localY, int localZ) {
    // Place crown
    const int crownHeight = 2;
    const int crownRadiusBottom = 4;
    const int crownRadiusTop = 2;
    for (int crownRow = 0; crownRow < crownHeight; ++crownRow) {
        const int crownY = localY + crownRow;

        // Lerp between bottom and top radii while moving up the crown
        const float crownHeightRatio = crownRow / static_cast<float>(crownHeight);
        const int crownRadius = std::lerp (
            crownRadiusBottom,
            crownRadiusTop,
            crownHeightRatio
        );
        const int crownRadiusSquared = crownRadius * crownRadius;
        for (int crownX = localX-crownRadius+1; crownX < localX+crownRadius; ++crownX) {
            for (int crownZ = localZ-crownRadius+1; crownZ < localZ+crownRadius; ++crownZ) {
                // Ignore blocks outside of radius
                const int distSquared = static_cast<int>(distanceSquared (
                    localX,
                    localZ,
                    crownX,
                    crownZ
                ));
                if (distSquared > crownRadiusSquared)
                    continue;
                
                // Ensure we are not overwritting blocks
                const BlockId blockId = chunk.getBlockId (
                    crownX,
                    crownY,
                    crownZ
                );
                if (blockId != BlockId::Air)
                    continue;

                chunk.setBlockId (
                    crownX,
                    crownY,
                    crownZ,
                    BlockId::AcaciaLeaves
                );
            }
        }
    }
}

// =======================================================================

void placeAcaciaBranch (ChunkData& chunk, int localX, int localY, int localZ, int dir, int length, int limit) {
    if (length >= limit) {
        placeAcaciaCanopy (chunk, localX, localY, localZ);
        return;
    }
    if (dir == NORTH) {
        chunk.setBlockId (localX, localY, localZ, BlockId::AcaciaLog);
        chunk.setBlockId (localX, localY, localZ+1, BlockId::AcaciaLog);
        placeAcaciaBranch (chunk, localX, localY+1, localZ+1, dir, length+1, limit);
    }
    else if (dir == EAST) {
        chunk.setBlockId (localX, localY, localZ, BlockId::AcaciaLog);
        chunk.setBlockId (localX+1, localY, localZ, BlockId::AcaciaLog);
        placeAcaciaBranch (chunk, localX+1, localY+1, localZ, dir, length+1, limit);
    }
    else if (dir == SOUTH) {
        chunk.setBlockId (localX, localY, localZ, BlockId::AcaciaLog);
        chunk.setBlockId (localX, localY, localZ-1, BlockId::AcaciaLog);
        placeAcaciaBranch (chunk, localX, localY+1, localZ-1, dir, length+1, limit);
    }
    else if (dir == WEST) {
        chunk.setBlockId (localX, localY, localZ, BlockId::AcaciaLog);
        chunk.setBlockId (localX-1, localY, localZ, BlockId::AcaciaLog);
        placeAcaciaBranch (chunk, localX-1, localY+1, localZ, dir, length+1, limit);
    }
}

// =======================================================================

void generateJungleTree (ChunkData& chunk, int localX, int localY, int localZ, std::mt19937& vegetationRNG) {
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    // Place trunk
    const int trunkHeight = std::lerp (15, 25, dist(vegetationRNG));
    for (int i = 0; i < trunkHeight; ++i) {
        chunk.setBlockId (localX, localY+i, localZ, BlockId::JungleLog);
    }
    // place tree roots
    const int rootOffset = std::lerp (0, 3, dist(vegetationRNG));
    placeJungleTrunkRoot (chunk, localX, localY+rootOffset, localZ, NORTH, 0, 4);
    placeJungleTrunkRoot (chunk, localX, localY+rootOffset, localZ, EAST , 0, 4);
    placeJungleTrunkRoot (chunk, localX, localY+rootOffset, localZ, SOUTH, 0, 4);
    placeJungleTrunkRoot (chunk, localX, localY+rootOffset, localZ, WEST , 0, 4);

    // Side branches
    const int numBranches = std::lerp (1, 3, dist(vegetationRNG));
    for (int b = 0; b < numBranches; ++b) {
        const int branchY = localY + std::lerp (
            4,
            trunkHeight,
            dist(vegetationRNG)
        );
        const int dir = std::lerp (0, 3, dist(vegetationRNG));
        const int heightLimit = std::lerp (1, 4, dist(vegetationRNG));
        placeJungleBranch (chunk, localX, branchY, localZ, dir, 0, heightLimit);
    }

    // Top branches
    const int numTopBranches = std::lerp (0, 2, dist(vegetationRNG));
    for (int b = 0; b < numTopBranches; ++b) {
        const int dir = std::lerp (0, 3, dist(vegetationRNG));
        const int heightLimit = std::lerp (2, 5, dist(vegetationRNG));
        placeJungleBranch (
            chunk,
            localX,
            localY+trunkHeight,
            localZ,
            dir,
            0,
            heightLimit
        );
    }

    // Put a canopy topper at the top of the trunk
    placeJungleCanopy (chunk, localX, localY+trunkHeight, localZ);

}

// =======================================================================

void placeJungleTrunkRoot (ChunkData& chunk, int localX, int localY, int localZ, int dir, int length, int limit) {
    if (length >= limit) {
        chunk.setBlockId (localX, localY, localZ, BlockId::JungleLog);
        return;
    }
    if (dir == NORTH) {
        chunk.setBlockId (localX, localY, localZ, BlockId::JungleLog);
        chunk.setBlockId (localX, localY, localZ+1, BlockId::JungleLog);
        placeJungleTrunkRoot (chunk, localX, localY-1, localZ+1, dir, length+1, limit);
    }
    else if (dir == EAST) {
        chunk.setBlockId (localX, localY, localZ, BlockId::JungleLog);
        chunk.setBlockId (localX+1, localY, localZ, BlockId::JungleLog);
        placeJungleTrunkRoot (chunk, localX+1, localY-1, localZ, dir, length+1, limit);
    }
    else if (dir == SOUTH) {
        chunk.setBlockId (localX, localY, localZ, BlockId::JungleLog);
        chunk.setBlockId (localX, localY, localZ-1, BlockId::JungleLog);
        placeJungleTrunkRoot (chunk, localX, localY-1, localZ-1, dir, length+1, limit);
    }
    else if (dir == WEST) {
        chunk.setBlockId (localX, localY, localZ, BlockId::JungleLog);
        chunk.setBlockId (localX-1, localY, localZ, BlockId::JungleLog);
        placeJungleTrunkRoot (chunk, localX-1, localY-1, localZ, dir, length+1, limit);
    }
}

// =======================================================================

void placeJungleCanopy (ChunkData& chunk, int localX, int localY, int localZ) {
    // Place crown
    const int crownHeight = 2;
    const int crownRadiusBottom = 4;
    const int crownRadiusTop = 2;
    for (int crownRow = 0; crownRow < crownHeight; ++crownRow) {
        const int crownY = localY + crownRow;

        // Lerp between bottom and top radii while moving up the crown
        const float crownHeightRatio = static_cast<float>(crownRow) / crownHeight;
        const float crownRadius = std::lerp (
            crownRadiusBottom,
            crownRadiusTop,
            crownHeightRatio
        );
        const float crownRadiusSquared = crownRadius * crownRadius;
        for (int crownX = localX-crownRadius+1; crownX < localX+crownRadius; ++crownX) {
            for (int crownZ = localZ-crownRadius+1; crownZ < localZ+crownRadius; ++crownZ) {
                // Ignore blocks outside of radius
                const float distSquared = distanceSquared (
                    localX,
                    localZ,
                    crownX,
                    crownZ
                );
                if (distSquared > crownRadiusSquared)
                    continue;
                
                // Ensure we are not overwritting blocks
                const BlockId blockId = chunk.getBlockId (
                    crownX,
                    crownY,
                    crownZ
                );
                if (blockId != BlockId::Air)
                    continue;

                // Place the block
                chunk.setBlockId (
                    crownX,
                    crownY,
                    crownZ,
                    BlockId::JungleLeaves
                );
            }
        }
    }
}

// =======================================================================

void placeJungleBranch (ChunkData& chunk, int localX, int localY, int localZ, int dir, int length, int limit) {
    if (length >= limit) {
        chunk.setBlockId (localX, localY, localZ, BlockId::JungleLog);
        placeJungleCanopy (chunk, localX, localY, localZ);
        return;
    }
    if (dir == NORTH) {
        chunk.setBlockId (localX, localY, localZ, BlockId::JungleLog);
        chunk.setBlockId (localX, localY, localZ+1, BlockId::JungleLog);
        placeJungleBranch (chunk, localX, localY+1, localZ+1, dir, length+1, limit);
    }
    else if (dir == EAST) {
        chunk.setBlockId (localX, localY, localZ, BlockId::JungleLog);
        chunk.setBlockId (localX+1, localY, localZ, BlockId::JungleLog);
        placeJungleBranch (chunk, localX+1, localY+1, localZ, dir, length+1, limit);
    }
    else if (dir == SOUTH) {
        chunk.setBlockId (localX, localY, localZ, BlockId::JungleLog);
        chunk.setBlockId (localX, localY, localZ-1, BlockId::JungleLog);
        placeJungleBranch (chunk, localX, localY+1, localZ-1, dir, length+1, limit);
    }
    else if (dir == WEST) {
        chunk.setBlockId (localX, localY, localZ, BlockId::JungleLog);
        chunk.setBlockId (localX-1, localY, localZ, BlockId::JungleLog);
        placeJungleBranch (chunk, localX-1, localY+1, localZ, dir, length+1, limit);
    }
}

// =======================================================================

void generateCactus (ChunkData& chunk, int localX, int localY, int localZ, std::mt19937& vegetationRNG) {
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    const int cactusHeight = std::lerp (1, 4, dist(vegetationRNG));
    for (int yoff = 0; yoff < cactusHeight; ++yoff) {
        chunk.setBlockId (localX, localY + yoff, localZ, BlockId::Cactus);
    }
}

} // namespace vox