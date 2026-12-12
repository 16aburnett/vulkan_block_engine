#include "chunk_render_system.hpp"

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include <stdexcept>

namespace vox {

// Push constants
// + quick to implement
// + high performance for frequently updating data
// - limited in size (typically 128 bytes)
// - tied to draw calls, making aggregation of draw calls difficult/impossible
// Most common use case is to pass transformation matrices or other small pieces of frequently changing data to shaders.
// Note: The color member is aligned to 16 bytes to satisfy Vulkan's std140 layout requirements for push constants.
struct SimplePushConstantData {
    glm::mat4 modelMatrix{1.0f};
    // Note: normalMatrix is mat3 but using mat4 for alignment purposes in push constants.
    glm::mat4 normalMatrix{1.0f};
    // **Add chunk position here
};

ChunkRenderSystem::ChunkRenderSystem(VoxDevice& dev, VkRenderPass renderPass, VkDescriptorSetLayout globalSetLayout, VkDescriptorSetLayout textureSetLayout) : device{dev} {
    createPipelineLayout(globalSetLayout, textureSetLayout);
    createPipeline(renderPass);
}

ChunkRenderSystem::~ChunkRenderSystem() {
    vkDestroyPipelineLayout(device.device(), pipelineLayout, nullptr);
}

void ChunkRenderSystem::createPipelineLayout(VkDescriptorSetLayout globalSetLayout, VkDescriptorSetLayout textureSetLayout) {

    VkPushConstantRange pushConstantRange{};
    // Signifies that we want the constants available for both vertex and fragment shaders.
    pushConstantRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = sizeof(SimplePushConstantData);

    std::vector<VkDescriptorSetLayout> descriptorSetLayouts{globalSetLayout, textureSetLayout};

    // Pipeline set layout is used to pass data to shaders, such as uniform buffers and textures.
    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = static_cast<uint32_t>(descriptorSetLayouts.size());
    pipelineLayoutInfo.pSetLayouts = descriptorSetLayouts.data();
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;

    if (vkCreatePipelineLayout(device.device(), &pipelineLayoutInfo, nullptr, &pipelineLayout) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create pipeline layout!");
    }
}

void ChunkRenderSystem::createPipeline(VkRenderPass renderPass) {
    assert(pipelineLayout != VK_NULL_HANDLE && "Pipeline layout must be created before creating pipeline.");

    PipelineConfigInfo pipelineConfig{};
    VoxPipeline::defaultPipelineConfigInfo(pipelineConfig);
    pipelineConfig.attributeDescriptions.clear();
    pipelineConfig.bindingDescriptions.clear();
    pipelineConfig.attributeDescriptions = SubchunkVertex::getAttributeDescriptions();
    pipelineConfig.bindingDescriptions = SubchunkVertex::getBindingDescriptions();
    // Render pass describes the attachments, subpasses, and dependencies used during rendering.
    // Example: buffer 0 is the color, and buffer 1 is the depth buffer.
    pipelineConfig.renderPass = renderPass;
    pipelineConfig.pipelineLayout = pipelineLayout;
    pipeline = std::make_unique<VoxPipeline>(
        device,
        "shaders/chunk_shader.vert.spv",
        "shaders/chunk_shader.frag.spv",
        pipelineConfig);
}

void ChunkRenderSystem::renderChunk(FrameInfo &frameInfo, Subchunk &subchunk) {
    pipeline->bind(frameInfo.commandBuffer);

    // Only need to bind this once, not per object
    vkCmdBindDescriptorSets(
        frameInfo.commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        pipelineLayout,
        0,
        1,
        &frameInfo.globalDescriptorSet,
        0,
        nullptr
    );
    vkCmdBindDescriptorSets(
        frameInfo.commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        pipelineLayout,
        1,
        1,
        &frameInfo.textureDescriptorSet,
        0,
        nullptr
    );

    if (subchunk.getVertexCount() > 0) {
        SimplePushConstantData push{};
        push.modelMatrix = subchunk.transform.mat4();
        // Note: glm is automatically converting normalMatrix from mat3 to mat4 for push constant here.
        push.normalMatrix = subchunk.transform.normalMatrix();

        vkCmdPushConstants(
            frameInfo.commandBuffer,
            pipelineLayout,
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
            0,
            sizeof(SimplePushConstantData),
            &push
        );
        subchunk.bind(frameInfo.commandBuffer);
        subchunk.draw(frameInfo.commandBuffer);
    }
}

void ChunkRenderSystem::renderWorld(FrameInfo &frameInfo, World &world) {
    pipeline->bind(frameInfo.commandBuffer);

    // Only need to bind this once, not per object
    vkCmdBindDescriptorSets(
        frameInfo.commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        pipelineLayout,
        0,
        1,
        &frameInfo.globalDescriptorSet,
        0,
        nullptr
    );
    vkCmdBindDescriptorSets(
        frameInfo.commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        pipelineLayout,
        1,
        1,
        &frameInfo.textureDescriptorSet,
        0,
        nullptr
    );

    for (const auto& [key, chunk] : world.getLoadedChunks()) {
        for (const auto& subchunk : chunk->getSubchunks()) {
            // Skip empty subchunks
            if (!subchunk) continue;
            // Skip subchunks that have no geometry (vertex count is 0)
            if (subchunk->getVertexCount() == 0) continue;
            SimplePushConstantData push{};
            push.modelMatrix = subchunk->transform.mat4();
            // Note: glm is automatically converting normalMatrix from mat3 to mat4 for push constant here.
            push.normalMatrix = subchunk->transform.normalMatrix();

            vkCmdPushConstants(
                frameInfo.commandBuffer,
                pipelineLayout,
                VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                0,
                sizeof(SimplePushConstantData),
                &push
            );
            subchunk->bind(frameInfo.commandBuffer);
            subchunk->draw(frameInfo.commandBuffer);
        }
    }
}

} // namespace vox