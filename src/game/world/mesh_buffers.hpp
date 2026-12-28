#pragma once

#include "../../engine/vox_buffer.hpp"

#include <cstdint>
#include <memory>

namespace vox {

struct MeshBuffers {
    std::unique_ptr<VoxBuffer> vertexBuffer;
    std::unique_ptr<VoxBuffer> indexBuffer;
    uint32_t vertexCount = 0;
    uint32_t indexCount = 0;
    bool isValid () const {
        return vertexBuffer && indexBuffer && vertexCount > 0 && indexCount > 0;
    }
};

struct SubchunkDeviceBuffers {
    MeshBuffers solidBlock;
    MeshBuffers water;
};

} // namespace vox
