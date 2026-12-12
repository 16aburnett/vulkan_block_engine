#pragma once

#include "../../engine/vox_pipeline.hpp"
#include "../../engine/vox_device.hpp"
#include "../vox_frame_info.hpp"
#include "../world/subchunk.hpp"
#include "../world/world.hpp"

#include <memory>

namespace vox {

class ChunkRenderSystem {
public:
    ChunkRenderSystem(VoxDevice &device, VkRenderPass renderPass, VkDescriptorSetLayout globalSetLayout, VkDescriptorSetLayout textureSetLayout);
    ~ChunkRenderSystem();

    ChunkRenderSystem(const ChunkRenderSystem &) = delete;
    ChunkRenderSystem &operator=(const ChunkRenderSystem &) = delete;
    void renderChunk(FrameInfo &frameInfo, Subchunk &subchunk);
    void renderWorld(FrameInfo &frameInfo, World &world);

private:
    void createPipelineLayout(VkDescriptorSetLayout globalSetLayout, VkDescriptorSetLayout textureSetLayout);
    void createPipeline(VkRenderPass renderPass);

    VoxDevice& device;
    std::unique_ptr<VoxPipeline> pipeline;
    VkPipelineLayout pipelineLayout;
};

} // namespace vox