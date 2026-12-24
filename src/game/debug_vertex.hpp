#pragma once

#include <glm/ext/vector_float3.hpp>
#include <vulkan/vulkan.h>

namespace vox {

// Represents a vertex used for debugging purposes, containing position and color information.
struct DebugVertex {
    glm::vec3 position;
    glm::vec3 color;
    static std::vector<VkVertexInputBindingDescription> getBindingDescriptions();
    static std::vector<VkVertexInputAttributeDescription> getAttributeDescriptions();
};

} // namespace vox