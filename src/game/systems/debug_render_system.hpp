#pragma once

#include "../../engine/vox_pipeline.hpp"
#include "../../engine/vox_device.hpp"
#include "../../engine/vox_swap_chain.hpp"
#include "../frame_info.hpp"
#include "../debug_vertex.hpp"

#include <memory>

namespace vox {

class DebugRenderSystem {
public:
    DebugRenderSystem(VoxDevice &device, VkRenderPass renderPass, VkDescriptorSetLayout globalSetLayout);
    ~DebugRenderSystem();

    DebugRenderSystem(const DebugRenderSystem &) = delete;
    DebugRenderSystem &operator=(const DebugRenderSystem &) = delete;

    void drawLine(glm::vec3 start, glm::vec3 end, glm::vec3 color);
    void drawAABB(glm::vec3 min, glm::vec3 max, glm::vec3 color);
    void drawFrustum(glm::mat4 inverseViewProjection, glm::vec3 color);

    void render(FrameInfo &frameInfo);

private:
    void createPipelineLayout(VkDescriptorSetLayout globalSetLayout);
    void createPipeline(VkRenderPass renderPass);

    VoxDevice& device;
    std::unique_ptr<VoxPipeline> pipeline;
    VkPipelineLayout pipelineLayout;

    // The debug render system keeps track of the vertices, rather than being passed them
    const size_t maxDebugVertices = 100000;
    // Push queue for collecting debug vertices to be rendered each frame
    std::vector<DebugVertex> debugVertices;
    // Each frame gets its own device accessible buffer
    // These are stored on the host and accessible via both host and device (over PCIe)
    // This is fine since we dont plan to have extremely large numbers of debug vertices per frame
    // And it is for debugging, so performance is not the biggest concern
    std::array<std::optional<VoxBuffer>, VoxSwapChain::MAX_FRAMES_IN_FLIGHT> debugVertexBuffers;
};

} // namespace vox