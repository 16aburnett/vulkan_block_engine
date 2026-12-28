#pragma once

#include <glm/ext/vector_float3.hpp>
#include <glm/ext/vector_float2.hpp>
#include <vulkan/vulkan.h>
#include <vector>

namespace vox {

struct SubchunkVertex {
    // FIXME: If we pass the subchunk position as a push constant, we only need to pass the local offset position
    // This allows us to significantly reduce localPos
    glm::vec3 localPos;   // 12 bytes (local chunk position, e.g., 0..16)
    // FIXME: Voxels are axis-aligned, so we could store the normal as a compact ID instead of a full vector
    glm::vec3 normal;     // 12 bytes (local normal vector)
    // FIXME: If we have the texture ID, then we dont need a texCoord since we can derive it in the shader (0,0 to 1,1)
    glm::vec2 texCoord;   // 8 bytes (texture coordinates)
    // FIXME: We probably dont need 2 billion textures, so we can reduce this to a smaller int type
    uint32_t textureId;    // 4 bytes (index into Texture Atlas)

    // Optimization opportunity: store normal and texture coordinates as compact IDs instead of full vectors
    // Then calculate the actual normal vector and texture coordinates in the shader using these IDs
    // uint32_t  normalId;   // 4 bytes  (0..5 for +X, -X, +Y, -Y, +Z, -Z)
    // uint32_t  textureId;  // 4 bytes  (index into Texture Atlas)
    // float     light;      // 4 bytes  (combined sky/block light + AO factor)

    static std::vector<VkVertexInputBindingDescription> getBindingDescriptions();
    static std::vector<VkVertexInputAttributeDescription> getAttributeDescriptions();
}; // Total: 36 bytes per vertex

/// Vertex structure for water meshes
struct SubchunkWaterVertex {
    glm::vec3 position;
    glm::vec3 normal;
    static std::vector<VkVertexInputBindingDescription> getBindingDescriptions();
    static std::vector<VkVertexInputAttributeDescription> getAttributeDescriptions();
};

} // namespace vox