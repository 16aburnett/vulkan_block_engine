#pragma once

#include "../../engine/vox_pipeline.hpp"
#include "../../engine/vox_device.hpp"
#include "../frame_info.hpp"

#include <memory>

namespace vox {

class PointLightSystem {
public:
    PointLightSystem(VoxDevice &device, VkRenderPass renderPass, VkDescriptorSetLayout globalSetLayout);
    ~PointLightSystem();

    PointLightSystem(const PointLightSystem &) = delete;
    PointLightSystem &operator=(const PointLightSystem &) = delete;
    void update(FrameInfo &frameInfo, GlobalUBO &ubo);
    void render(FrameInfo &frameInfo);

private:
    void createPipelineLayout(VkDescriptorSetLayout globalSetLayout);
    void createPipeline(VkRenderPass renderPass);

    VoxDevice& device;
    std::unique_ptr<VoxPipeline> pipeline;
    VkPipelineLayout pipelineLayout;
};

} // namespace vox