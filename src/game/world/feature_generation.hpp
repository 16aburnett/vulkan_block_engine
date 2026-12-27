#pragma once

#include "chunk_data.hpp"

#include <random>

namespace vox {

void generateOakTree(ChunkData& chunk, int localX, int localY, int localZ, std::mt19937& rng);
void generatePineTree(ChunkData& chunk, int localX, int localY, int localZ, std::mt19937& rng);
void generateAcaciaTree(ChunkData& chunk, int localX, int localY, int localZ, std::mt19937& rng);
void placeAcaciaCanopy(ChunkData& chunk, int localX, int localY, int localZ, std::mt19937& rng);
void placeAcaciaBranch(ChunkData& chunk, int localX, int localY, int localZ, int dir, int length, int limit);
void generateJungleTree(ChunkData& chunk, int localX, int localY, int localZ, std::mt19937& rng);
void placeJungleTrunkRoot(ChunkData& chunk, int localX, int localY, int localZ, int dir, int length, int limit);
void placeJungleCanopy(ChunkData& chunk, int localX, int localY, int localZ);
void placeJungleBranch(ChunkData& chunk, int localX, int localY, int localZ, int dir, int length, int limit);
void generateCactus(ChunkData& chunk, int localX, int localY, int localZ, std::mt19937& rng);

} // namespace vox