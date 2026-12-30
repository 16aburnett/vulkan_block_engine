#include "debug_render_system.hpp"

#include "../debug_vertex.hpp"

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

DebugRenderSystem::DebugRenderSystem(VoxDevice& dev, VkRenderPass renderPass, VkDescriptorSetLayout globalSetLayout) : device{dev} {
    createPipelineLayout(globalSetLayout);
    createPipeline(renderPass);
    debugVertices.reserve(maxDebugVertices);
    for (size_t i = 0; i < VoxSwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        debugVertexBuffers[i].emplace(
            device,
            maxDebugVertices * sizeof(DebugVertex),
            1,
            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
            VMA_MEMORY_USAGE_AUTO,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT
        );
        // Keep the buffer mapped so we can directly write to it each frame without remapping.
        debugVertexBuffers[i]->map();
    }
}

DebugRenderSystem::~DebugRenderSystem() {
    vkDestroyPipelineLayout(device.device(), pipelineLayout, nullptr);
}

void DebugRenderSystem::createPipelineLayout(VkDescriptorSetLayout globalSetLayout) {

    VkPushConstantRange pushConstantRange{};
    // Signifies that we want the constants available for both vertex and fragment shaders.
    pushConstantRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = sizeof(SimplePushConstantData);

    std::vector<VkDescriptorSetLayout> descriptorSetLayouts{globalSetLayout};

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

void DebugRenderSystem::createPipeline(VkRenderPass renderPass) {
    assert(pipelineLayout != VK_NULL_HANDLE && "Pipeline layout must be created before creating pipeline.");

    PipelineConfigInfo pipelineConfig{};
    VoxPipeline::defaultPipelineConfigInfo(pipelineConfig);
    // Configure the input assembly to render lines instead of triangles.
    pipelineConfig.inputAssemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
    pipelineConfig.inputAssemblyInfo.primitiveRestartEnable = VK_FALSE;
    // No front and back faces to cull for lines
    pipelineConfig.rasterizationInfo.cullMode = VK_CULL_MODE_NONE;
    pipelineConfig.depthStencilInfo.depthTestEnable = VK_TRUE;
    pipelineConfig.depthStencilInfo.depthCompareOp = VK_COMPARE_OP_LESS;
    pipelineConfig.attributeDescriptions.clear();
    pipelineConfig.bindingDescriptions.clear();
    pipelineConfig.attributeDescriptions = DebugVertex::getAttributeDescriptions();
    pipelineConfig.bindingDescriptions = DebugVertex::getBindingDescriptions();
    // Render pass describes the attachments, subpasses, and dependencies used during rendering.
    // Example: buffer 0 is the color, and buffer 1 is the depth buffer.
    pipelineConfig.renderPass = renderPass;
    pipelineConfig.pipelineLayout = pipelineLayout;
    pipeline = std::make_unique<VoxPipeline>(
        device,
        "shaders/debug_shader.vert.spv",
        "shaders/debug_shader.frag.spv",
        pipelineConfig);
}

void DebugRenderSystem::drawLine(glm::vec3 start, glm::vec3 end, glm::vec3 color) {
    // Ensure adding line does not exceed the maximum number of debug vertices.
    if (debugVertices.size() + 2 > maxDebugVertices) {
        return;
    }
    debugVertices.push_back({start, color});
    debugVertices.push_back({end, color});
}

void DebugRenderSystem::drawAABB(glm::vec3 min, glm::vec3 max, glm::vec3 color) {
    // Draw the 12 edges of the AABB as lines.
    drawLine(glm::vec3(min.x, min.y, min.z), glm::vec3(max.x, min.y, min.z), color);
    drawLine(glm::vec3(min.x, min.y, min.z), glm::vec3(min.x, max.y, min.z), color);
    drawLine(glm::vec3(min.x, min.y, min.z), glm::vec3(min.x, min.y, max.z), color);

    drawLine(glm::vec3(max.x, max.y, min.z), glm::vec3(min.x, max.y, min.z), color);
    drawLine(glm::vec3(max.x, max.y, min.z), glm::vec3(max.x, min.y, min.z), color);
    drawLine(glm::vec3(max.x, max.y, min.z), glm::vec3(max.x, max.y, max.z), color);

    drawLine(glm::vec3(min.x, max.y, max.z), glm::vec3(min.x, min.y, max.z), color);
    drawLine(glm::vec3(min.x, max.y, max.z), glm::vec3(min.x, max.y, min.z), color);
    drawLine(glm::vec3(min.x, max.y, max.z), glm::vec3(max.x, max.y, max.z), color);

    drawLine(glm::vec3(max.x, min.y, max.z), glm::vec3(min.x, min.y, max.z), color);
    drawLine(glm::vec3(max.x, min.y, max.z), glm::vec3(max.x, min.y, min.z), color);
    drawLine(glm::vec3(max.x, min.y, max.z), glm::vec3(max.x, max.y, max.z), color);
}

void DebugRenderSystem::drawFrustum(glm::mat4 inverseViewProjection, glm::vec3 color) {
    // Define the 8 corners of the frustum in NDC space.
    glm::vec4 ndcCorners[8] = {
        glm::vec4(-1, -1, -1, 1),
        glm::vec4( 1, -1, -1, 1),
        glm::vec4(-1,  1, -1, 1),
        glm::vec4( 1,  1, -1, 1),
        glm::vec4(-1, -1,  1, 1),
        glm::vec4( 1, -1,  1, 1),
        glm::vec4(-1,  1,  1, 1),
        glm::vec4( 1,  1,  1, 1)
    };

    // Transform the corners to world space.
    glm::vec3 frustumCorners[8];
    for (int i = 0; i < 8; ++i) {
        glm::vec4 worldPos = inverseViewProjection * ndcCorners[i];
        frustumCorners[i] = glm::vec3(worldPos) / worldPos.w;
    }

    // Draw the 12 edges of the frustum.
    drawLine(frustumCorners[0], frustumCorners[1], color);
    drawLine(frustumCorners[0], frustumCorners[2], color);
    drawLine(frustumCorners[0], frustumCorners[4], color);

    drawLine(frustumCorners[1], frustumCorners[3], color);
    drawLine(frustumCorners[1], frustumCorners[5], color);

    drawLine(frustumCorners[2], frustumCorners[3], color);
    drawLine(frustumCorners[2], frustumCorners[6], color);

    drawLine(frustumCorners[3], frustumCorners[7], color);

    drawLine(frustumCorners[4], frustumCorners[5], color);
    drawLine(frustumCorners[4], frustumCorners[6], color);

    drawLine(frustumCorners[5], frustumCorners[7], color);
    drawLine(frustumCorners[6], frustumCorners[7], color);
}

void DebugRenderSystem::render(FrameInfo &frameInfo) {

    // Ensure there are debug lines to draw
    if (debugVertices.empty()) {
        return;
    }

    // Update the device-accessible vertex buffer with the debug vertices
    debugVertexBuffers[frameInfo.frameIndex]->writeToBuffer(debugVertices.data(), debugVertices.size() * sizeof(DebugVertex));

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

    // Bind the vertex buffer
    VkBuffer vertexBuffers[] = { debugVertexBuffers[frameInfo.frameIndex]->getBuffer() };
    VkDeviceSize offsets[] = { 0 };
    vkCmdBindVertexBuffers(frameInfo.commandBuffer, 0, 1, vertexBuffers, offsets);

    // Draw the debug vertices as lines.
    vkCmdDraw(frameInfo.commandBuffer, static_cast<uint32_t>(debugVertices.size()), 1, 0, 0);

    // Clear the debug vertices for the next frame
    debugVertices.clear();

}

} // namespace vox