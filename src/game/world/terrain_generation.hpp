#pragma once

#include "chunk_data.hpp"

#include <cstdint>

namespace vox {

std::shared_ptr<ChunkData> generateSimpleTerrain(uint32_t chunkIndexX, uint32_t chunkIndexZ);

} // namespace vox