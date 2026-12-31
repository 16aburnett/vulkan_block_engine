#include "water_render_system.hpp"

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

WaterRenderSystem::WaterRenderSystem(VoxDevice& dev, VkRenderPass renderPass, VkDescriptorSetLayout globalSetLayout, VkDescriptorSetLayout textureSetLayout) : device{dev} {
    createPipelineLayout(globalSetLayout, textureSetLayout);
    createPipeline(renderPass);

    // Create the indirect buffer for multi-draw indirect rendering.
    // One per frame in flight so new frame updates dont break old frames that are still being rendered.
    for (size_t i = 0; i < VoxSwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        indirectDrawCmdBuffers[i] = std::make_unique<VoxBuffer>(
            device,
            sizeof(VkDrawIndexedIndirectCommand),
            maxIndirectDrawCommands,
            VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,
            VMA_MEMORY_USAGE_AUTO,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
            VMA_ALLOCATION_CREATE_MAPPED_BIT
        );
        // Leave the memory mapped
        indirectDrawCmdBuffers[i]->map();
    }
}

WaterRenderSystem::~WaterRenderSystem() {
    vkDestroyPipelineLayout(device.device(), pipelineLayout, nullptr);
}

void WaterRenderSystem::createPipelineLayout(VkDescriptorSetLayout globalSetLayout, VkDescriptorSetLayout textureSetLayout) {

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

void WaterRenderSystem::createPipeline(VkRenderPass renderPass) {
    assert(pipelineLayout != VK_NULL_HANDLE && "Pipeline layout must be created before creating pipeline.");

    PipelineConfigInfo pipelineConfig{};
    VoxPipeline::defaultPipelineConfigInfo(pipelineConfig);
    pipelineConfig.attributeDescriptions.clear();
    pipelineConfig.bindingDescriptions.clear();
    pipelineConfig.attributeDescriptions = SubchunkWaterVertex::getAttributeDescriptions();
    pipelineConfig.bindingDescriptions = SubchunkWaterVertex::getBindingDescriptions();
    // Render pass describes the attachments, subpasses, and dependencies used during rendering.
    // Example: buffer 0 is the color, and buffer 1 is the depth buffer.
    pipelineConfig.renderPass = renderPass;
    pipelineConfig.pipelineLayout = pipelineLayout;

    // Configure color blending for the water pipeline
    pipelineConfig.colorBlendAttachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
        VK_COLOR_COMPONENT_A_BIT;
    pipelineConfig.colorBlendAttachment.blendEnable = VK_TRUE;
    pipelineConfig.colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    pipelineConfig.colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    pipelineConfig.colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
    pipelineConfig.colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    pipelineConfig.colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    pipelineConfig.colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;

    // Depth stencil state
    // Disable depth writing for water to allow transparency blending with objects behind it.
    pipelineConfig.depthStencilInfo.depthWriteEnable = VK_FALSE;

    // Rasteruzation / Culling
    // Keeping back faces so water is visible from below as well
    pipelineConfig.rasterizationInfo.cullMode = VK_CULL_MODE_NONE;

    pipeline = std::make_unique<VoxPipeline>(
        device,
        "shaders/water_shader.vert.spv",
        "shaders/water_shader.frag.spv",
        pipelineConfig);
}

void WaterRenderSystem::renderWorld(FrameInfo &frameInfo, World &world, DebugRenderSystem &debugRenderSystem) {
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

    Frustum frustum = frameInfo.camera.calculateFrustum();
    if (frameInfo.debugState.freezeFrustum)
        frustum = frameInfo.debugState.frozenFrustum;

    // Draw debug wireframe for camera frustum
    if (frameInfo.debugState.showDebug && frameInfo.debugState.showFrustum) {
        glm::mat4 inverseViewProj{1.0f};
        if (frameInfo.debugState.freezeFrustum)
            inverseViewProj = frameInfo.debugState.frozenInvViewProjMatrix;
        else
            inverseViewProj = glm::inverse(frameInfo.camera.getProjection() * frameInfo.camera.getView());
        debugRenderSystem.drawFrustum(inverseViewProj, glm::vec3(1.0f, 0.0f, 0.0f));
    }

    // Getting a pointer to the mapped cmd buffer memory so we can write to it
    auto* cmds = static_cast<VkDrawIndexedIndirectCommand*>(indirectDrawCmdBuffers[frameInfo.frameIndex]->getMappedMemory());
    uint32_t drawCount = 0;

    for (auto subchunk : world.getSubchunksToDraw()) {
        // Skip empty subchunks
        if (!subchunk) continue;

        // Add debug bounding box
        // FIXME: If a subchunk only has water, then we dont get a debug wireframe
        // if (frameInfo.debugState.showDebug && frameInfo.debugState.showSubchunkAABBs)
            // debugRenderSystem.drawAABB(subchunk->aabbMin, subchunk->aabbMax, glm::vec3(1.0f, 1.0f, 1.0f));

        // Skip subchunks that have no geometry (vertex count is 0)
        // This should not happen
        if (!subchunk->hasMesh()) continue;

        // Skip subchunks that dont have water meshes
        auto &waterMesh = subchunk->getMeshDeviceData().water;
        if (!waterMesh) continue;

        // Ensure subchunk is within camera frustum (using fast AABB-Frustum test)
        bool insideFrustum = true;
        const std::array<glm::vec4, 6> planes = {frustum.left, frustum.right, frustum.bottom, frustum.top, frustum.near, frustum.far};
        for (const glm::vec4& plane : planes) {
            // Furthest away point along the plane normal
            glm::vec3 furthestAwayPoint{};
            furthestAwayPoint.x = (plane.x >= 0) ? subchunk->aabbMax.x : subchunk->aabbMin.x;
            furthestAwayPoint.y = (plane.y >= 0) ? subchunk->aabbMax.y : subchunk->aabbMin.y;
            furthestAwayPoint.z = (plane.z >= 0) ? subchunk->aabbMax.z : subchunk->aabbMin.z;
            // If the check returns negative, then the entire subchunk is on the opposite side of the frustum plane's inward normal
            // Aka, completely outside of the frustum
            if (glm::dot(glm::vec3(plane), furthestAwayPoint) + plane.w < 0) {
                insideFrustum = false;
                break;
            }
        }
        if (!insideFrustum) continue;

        cmds[drawCount++] = VkDrawIndexedIndirectCommand{
            .indexCount = waterMesh.indexCount,
            .instanceCount = 1,
            .firstIndex = static_cast<uint32_t>(waterMesh.indexSlice.offset / sizeof(uint32_t)),
            .vertexOffset = static_cast<int32_t>(waterMesh.vertexSlice.offset / sizeof(SubchunkWaterVertex)),
            .firstInstance = 0
        };
    }

    // Ensure we found something to draw
    if (drawCount == 0) return;

    // Bind the full vertex and index buffer arenas for the solid subchunks
    auto vertexBuffer = world.getWaterVertexBufferArena()->getBuffer().getBuffer();
    VkDeviceSize vertexOffset = 0;
    auto indexBuffer = world.getSharedIndexBufferArena()->getBuffer().getBuffer();
    VkDeviceSize indexOffset = 0;
    VkBuffer buffers[] = {vertexBuffer};
    VkDeviceSize offsets[] = {vertexOffset};
    vkCmdBindVertexBuffers(frameInfo.commandBuffer, 0, 1, buffers, offsets);
    vkCmdBindIndexBuffer(frameInfo.commandBuffer, indexBuffer, indexOffset, VK_INDEX_TYPE_UINT32);

    // Record the indirect draw commands for the solid subchunks
    vkCmdDrawIndexedIndirect(
        frameInfo.commandBuffer,
        indirectDrawCmdBuffers[frameInfo.frameIndex]->getBuffer(),
        0,
        drawCount,
        sizeof(VkDrawIndexedIndirectCommand)
    );
}

} // namespace vox