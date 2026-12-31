#pragma once

#include "../../engine/vox_buffer_arena.hpp"

#include <cstdint>

namespace vox {

struct MeshAllocation {
    VoxBufferArenaSlice vertexSlice;
    VoxBufferArenaSlice indexSlice;
    uint32_t indexCount = 0;
    bool isValid () const {
        return indexCount > 0 &&
            vertexSlice.allocation != VK_NULL_HANDLE &&
            indexSlice.allocation != VK_NULL_HANDLE;
    }
    explicit operator bool() const {
        return isValid();
    }
};

struct SubchunkMeshDeviceData {
    MeshAllocation solid;
    MeshAllocation water;
};

} // namespace vox
