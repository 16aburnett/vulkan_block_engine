#pragma once

#include "../../engine/vox_pipeline.hpp"
#include "../../engine/vox_device.hpp"
#include "../frame_info.hpp"

#include <memory>

namespace vox {

class TexturedRenderSystem {
public:
    TexturedRenderSystem(VoxDevice &device, VkRenderPass renderPass, VkDescriptorSetLayout globalSetLayout, VkDescriptorSetLayout textureSetLayout);
    ~TexturedRenderSystem();

    TexturedRenderSystem(const TexturedRenderSystem &) = delete;
    TexturedRenderSystem &operator=(const TexturedRenderSystem &) = delete;
    void renderGameObjects(FrameInfo &frameInfo);

private:
    void createPipelineLayout(VkDescriptorSetLayout globalSetLayout, VkDescriptorSetLayout textureSetLayout);
    void createPipeline(VkRenderPass renderPass);

    VoxDevice& device;
    std::unique_ptr<VoxPipeline> pipeline;
    VkPipelineLayout pipelineLayout;
};

} // namespace vox