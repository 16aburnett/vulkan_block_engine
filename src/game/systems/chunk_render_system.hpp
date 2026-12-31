#pragma once

#include "../../engine/vox_pipeline.hpp"
#include "../../engine/vox_device.hpp"
#include "../frame_info.hpp"
#include "../world/world.hpp"
#include "debug_render_system.hpp"

#include <memory>

namespace vox {

class ChunkRenderSystem {
public:
    ChunkRenderSystem(VoxDevice &device, VkRenderPass renderPass, VkDescriptorSetLayout globalSetLayout, VkDescriptorSetLayout textureSetLayout);
    ~ChunkRenderSystem();

    ChunkRenderSystem(const ChunkRenderSystem &) = delete;
    ChunkRenderSystem &operator=(const ChunkRenderSystem &) = delete;
    void renderWorld(FrameInfo &frameInfo, World &world, DebugRenderSystem &debugRenderSystem);

private:
    void createPipelineLayout(VkDescriptorSetLayout globalSetLayout, VkDescriptorSetLayout textureSetLayout);
    void createPipeline(VkRenderPass renderPass);

    VoxDevice& device;
    std::unique_ptr<VoxPipeline> pipeline;
    VkPipelineLayout pipelineLayout;
    std::array<std::unique_ptr<VoxBuffer>, VoxSwapChain::MAX_FRAMES_IN_FLIGHT> indirectDrawCmdBuffers;
    // Maximum number of indirect draw commands.
    // 65563 chosen as a conservative worst-case scenario (25 render distance -> ((25*2+1)^2)*16=41616 subchunks max)
    static constexpr uint32_t maxIndirectDrawCommands = 65563;
};

} // namespace vox