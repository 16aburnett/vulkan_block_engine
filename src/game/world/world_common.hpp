#pragma once

#include <array>
#include <cmath>
#include <cstdint>

namespace vox {

constexpr int SUBCHUNK_SIZE = 16;
constexpr int SUBCHUNKS_PER_CHUNK = 16;
constexpr int CHUNK_SIZE = SUBCHUNK_SIZE;
constexpr int CHUNK_HEIGHT = SUBCHUNKS_PER_CHUNK * SUBCHUNK_SIZE;
constexpr int WORLD_HEIGHT = CHUNK_HEIGHT;

inline constexpr bool debugEnabled = false;

constexpr size_t INVALID = static_cast<size_t>(-1);

/**
 * Converts the given world coordinates to the cooresponding block index
 * Example: position(17.5, 32.453, 20.3444) is block(17, 32, 20)
 * @param {*} worldX
 * @param {*} worldY
 * @param {*} worldZ
 * @returns
 */
static inline std::array<int32_t, 3> convertWorldPosToBlockIndex (float worldX, float worldY, float worldZ)
{
    float blockWidth = 1.0f;
    int32_t blockIndexX = static_cast<int32_t>(std::floor (worldX / blockWidth));
    int32_t blockIndexY = static_cast<int32_t>(std::floor (worldY / blockWidth));
    int32_t blockIndexZ = static_cast<int32_t>(std::floor (worldZ / blockWidth));
    return {blockIndexX, blockIndexY, blockIndexZ};
}

//========================================================================

// converts the given world coordinates to the containing chunk's
// chunk index
// Example: position(17, 32, 20) is in chunk(1, 0, 1)
// Chunks span the full height of the world so the Y value
// does not mean anything
static inline std::array<int32_t, 3> convertWorldPosToChunkIndex (float worldX, float worldY, float worldZ)
{
    float blockWidth = 1.0f;
    int32_t chunkIndexX = static_cast<int32_t>(std::floor (worldX / (SUBCHUNK_SIZE * blockWidth)));
    int32_t chunkIndexY = static_cast<int32_t>(std::floor (worldY / (CHUNK_HEIGHT  * blockWidth)));
    int32_t chunkIndexZ = static_cast<int32_t>(std::floor (worldZ / (SUBCHUNK_SIZE * blockWidth)));
    return {chunkIndexX, chunkIndexY, chunkIndexZ};
}

//========================================================================

// Converts the given block position to block index relative to the
// containing chunk.
static inline std::array<int32_t, 3> convertBlockToChunkBlockIndex (int32_t x, int32_t y, int32_t z)
{
    int32_t chunkBlockX = x < 0 ? (x + 1) % SUBCHUNK_SIZE + (SUBCHUNK_SIZE - 1) : x % SUBCHUNK_SIZE;
    int32_t chunkBlockY = y < 0 ? (y + 1) % CHUNK_HEIGHT  + (CHUNK_HEIGHT  - 1) : y % CHUNK_HEIGHT;
    int32_t chunkBlockZ = z < 0 ? (z + 1) % SUBCHUNK_SIZE + (SUBCHUNK_SIZE - 1) : z % SUBCHUNK_SIZE;
    return {chunkBlockX, chunkBlockY, chunkBlockZ};
}

//========================================================================

/**
 * Converts the given world position to the containing chunk block index
 * @param {Number} x
 * @param {Number} y
 * @param {Number} z
 */
static inline std::array<int32_t, 3> convertWorldToChunkBlockIndex (float x, float y, float z)
{
    auto blockIndex = convertWorldPosToBlockIndex (x, y, z);
    return convertBlockToChunkBlockIndex (blockIndex[0], blockIndex[1], blockIndex[2]);
}


} // namespace vox